// This is needed to enable necessary declarations in sys/
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "tego_sdk/async_io/async_can.hpp"

#include <net/if.h>
#include <poll.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>

#include <cassert>
#include <iostream>

#include "asyncio_utils.hpp"

using namespace tegocore;

using asio::buffer;
using asio::io_service;
using std::error_code;

std::atomic<size_t> ASyncCAN::conn_id_counter{0};

ASyncCAN::ASyncCAN(std::string device) : tx_total_frames(0),
                                         rx_total_frames(0),
                                         last_tx_total_frames(0),
                                         last_rx_total_frames(0),
                                         last_iostat(steady_clock::now()),
                                         io_service(),
                                         stream(io_service)
{
    conn_id = conn_id_counter.fetch_add(1);
    open(device);
}

ASyncCAN::~ASyncCAN()
{
    close();
}

void ASyncCAN::open(std::string device)
{
    const size_t iface_name_size = strlen(device.c_str()) + 1;
    if (iface_name_size > IFNAMSIZ)
        return;

    can_fd_ = socket(PF_CAN, SOCK_RAW | SOCK_NONBLOCK, CAN_RAW);
    if (can_fd_ < 0)
        return;

    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    memcpy(ifr.ifr_name, device.c_str(), iface_name_size);

    const int ioctl_result = ioctl(can_fd_, SIOCGIFINDEX, &ifr);
    if (ioctl_result < 0)
    {
        ::close(can_fd_);
        can_fd_ = -1;
        return;
    }

    struct sockaddr_can addr;
    memset(&addr, 0, sizeof(addr));
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;

    const int bind_result = bind(can_fd_, (struct sockaddr *)&addr, sizeof(addr));
    if (bind_result < 0)
    {
        ::close(can_fd_);
        can_fd_ = -1;
        return;
    }

    can_interface_opened_.store(true);

    // give some work to io_service before start
    stream.assign(can_fd_);
    io_service.post(std::bind(&ASyncCAN::do_read, this));

    // run io_service for async io
    io_thread = std::thread([this]() {
        set_this_thread_name("mcan%zu", conn_id);
        io_service.run();
    });
}

void ASyncCAN::close()
{
    std::lock_guard<std::mutex> lock(close_mutex_);
    const bool was_open = can_interface_opened_.exchange(false);
    io_service.stop();

    if (can_fd_ >= 0)
    {
        ::close(can_fd_);
        can_fd_ = -1;
    }

    // A read-error callback can call close() from io_thread itself. It must
    // not attempt to join itself; the owner will join it on the next close.
    if (io_thread.joinable() && io_thread.get_id() != std::this_thread::get_id())
        io_thread.join();

    io_service.reset();

    if (was_open && port_closed_cb)
        port_closed_cb();
}

ASyncCAN::IOStat ASyncCAN::get_iostat()
{
    std::lock_guard<std::recursive_mutex> lock(iostat_mutex);
    IOStat stat;

    stat.tx_total_frames = tx_total_frames;
    stat.rx_total_frames = rx_total_frames;

    auto d_tx = stat.tx_total_frames - last_tx_total_frames;
    auto d_rx = stat.rx_total_frames - last_rx_total_frames;
    last_tx_total_frames = stat.tx_total_frames;
    last_rx_total_frames = stat.rx_total_frames;

    auto now = steady_clock::now();
    auto dt = now - last_iostat;
    last_iostat = now;

    const float dt_s = std::chrono::duration<float>(dt).count();

    stat.tx_speed = dt_s > 0.0f ? d_tx / dt_s : 0.0f;
    stat.rx_speed = dt_s > 0.0f ? d_rx / dt_s : 0.0f;

    return stat;
}

void ASyncCAN::iostat_tx_add(size_t frame)
{
    tx_total_frames += frame;
}

void ASyncCAN::iostat_rx_add(size_t frame)
{
    rx_total_frames += frame;
}

void ASyncCAN::send_frame(const can_frame &tx_frame)
{
    if (!is_open())
        return;

    iostat_tx_add(1);
    auto frame = std::make_shared<can_frame>(tx_frame);
    stream.async_write_some(asio::buffer(frame.get(), sizeof(*frame)),
                            [frame](error_code error, size_t bytes_transferred) {
                                (void)error;
                                (void)bytes_transferred;
                                // std::cout << "frame sent" << std::endl;
                            });
}

void ASyncCAN::call_receive_callback(can_frame *rx_frame)
{
    // keep track of statistics
    iostat_rx_add(1);

    // call the actual parser
    if (receive_cb)
        receive_cb(rx_frame);
    else
        default_receive_callback(rx_frame);
}

void ASyncCAN::default_receive_callback(can_frame *rx_frame)
{
    // do nothing
    // std::cerr << "no callback function set" << std::endl;
    std::cout << std::hex << rx_frame->can_id << "  ";
    for (int i = 0; i < rx_frame->can_dlc; i++)
        std::cout << std::hex << int(rx_frame->data[i]) << " ";
    std::cout << std::dec << std::endl;
}

void ASyncCAN::do_read()
{
    // ASyncCAN is owned by TegoBase, which joins this IO thread before
    // releasing the object. Capturing `this` also avoids calling
    // shared_from_this() from the constructor-started thread.
    asio::async_read(
        stream, asio::buffer(&rcv_frame, sizeof(rcv_frame)),
        [this](error_code error, size_t bytes_transferred) {
            if (error)
            {
                if (error != asio::error::operation_aborted)
                {
                    std::cerr << "read error in connection " << conn_id << " : "
                              << error.message().c_str() << std::endl;
                }
                close();
                return;
            }

            if (bytes_transferred != sizeof(rcv_frame))
            {
                std::cerr << "short CAN frame read in connection " << conn_id << std::endl;
                close();
                return;
            }

            call_receive_callback(&rcv_frame);
            if (is_open())
                do_read();
        });
}
