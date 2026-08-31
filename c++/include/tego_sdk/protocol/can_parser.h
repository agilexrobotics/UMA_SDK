#ifndef CAN_PARSER_H
#define CAN_PARSER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#include "tego_sdk/protocol/protocol.h"

#ifdef __linux__
#include <linux/can.h>
#else
struct can_frame
{
    uint32_t can_id;
    uint8_t can_dlc;
    uint8_t data[8]__attribute__((aligned(8)));
};
#endif

bool DecodeStatusMsgFromCAN(const struct can_frame *rx_frame, MtStatusMessage *msg);

void EncodeMtResetControlMsgToCAN(const ResetControlMessage *msg, struct can_frame *tx_frame);
void EncodeHandleMotorControlMsgToCAN(const HandleMotorControlMessage *msg, struct can_frame *tx_frame);
void EncodeHandleLightControlMsgToCAN(const HandleLightControlMessage *msg, struct can_frame *tx_frame);

#ifdef __cplusplus
}
#endif

#endif /* CAN_PARSER_H */
