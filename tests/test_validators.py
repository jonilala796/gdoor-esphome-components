"""Run with: python tests/test_validators.py (needs `pip install esphome`)."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import esphome.config_validation as cv
from components.gdoor.binary_sensor import validate_binary_sensor_config
from components.gdoor.event import validate_event_config
from components.gdoor.output import validate_payload_with_crc

FRAME = "011011A286FD0360A04A"


def rejects(validator, value):
    try:
        validator(value)
    except cv.Invalid:
        return True
    return False


def event(**kwargs):
    return {"filter_event_type": "press", **kwargs}


assert rejects(validate_event_config, event(action="BUTTON_RING", event_types=["ring"]))
assert not rejects(validate_event_config, event(action="BUTTON_RING", event_types=["press"]))
assert rejects(validate_event_config, event(busdata={"press": [FRAME]}, source="A286FD"))
assert rejects(validate_binary_sensor_config, {"busdata": [FRAME], "source": "A286FD"})
assert not rejects(validate_binary_sensor_config, {"busdata": [FRAME]})

assert not rejects(validate_payload_with_crc, FRAME)
assert rejects(validate_payload_with_crc, "00")  # no data before the CRC
assert not rejects(validate_payload_with_crc, "01" * 23 + "17")  # 24 bytes
assert rejects(validate_payload_with_crc, "01" * 24 + "18")  # 25 bytes

print("ok")
