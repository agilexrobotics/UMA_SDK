import time
from uma_sdk import HandleLightControlCmd, LightColorId, UmaBase

with UmaBase.open("can0") as device:
    cmd = HandleLightControlCmd(color_id=LightColorId.ORANGE)
    device.set_handle_light_command(cmd)
    time.sleep(0.1)
