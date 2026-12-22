import time
from uma_sdk import UmaBase

with UmaBase.open("can0") as device:
    idle_timeout = 5.0
    last_event_count = device.get_uma_state().key_event_get
    received_event = False

    print("Press a handle button...", flush=True)
    deadline = time.monotonic() + idle_timeout
    while time.monotonic() < deadline:
        state = device.get_uma_state()
        if state.key_event_get != last_event_count:
            last_event_count = state.key_event_get
            received_event = True
            deadline = time.monotonic() + idle_timeout
            event = state.key_event_state
            print(f"key={event.key_id} click={event.click_type}", flush=True)
        time.sleep(0.01)

    if not received_event:
        raise SystemExit("No key event")
