import esphome.codegen as cg
import esphome.config_validation as cv
import esphome.final_validate as fv
from esphome.components import output
from esphome.const import CONF_NAME
from .. import DOMAIN, GdoorComponent, gdoor_esphome_ns, _HEX_RE, _crc_of
from ..event import event_types_for

CODEOWNERS = ["@dtill"]
DEPENDENCIES = [DOMAIN]

CONF_PAYLOAD = "payload"
CONF_TX_EVENT_ID = "tx_event_id"
CONF_TX_EVENT_TYPE = "tx_event_type"


GDoorBusWrite = gdoor_esphome_ns.class_("GDoorBusWrite", output.BinaryOutput, cg.Component)
# Reference only — avoids circular import; full class is defined in event/__init__.py
GDoorBusEvent = gdoor_esphome_ns.class_("GDoorBusEvent")

def validate_payload_with_crc(value):
    """Validate that the payload is a valid hex string with correct CRC. Normalises to uppercase."""
    value = cv.string_strict(value).strip().upper()
    if not _HEX_RE.match(value):
        raise cv.Invalid("Payload must be a valid hexadecimal string (e.g., '011041A1B14A0000A18F1E')")
    if len(value) % 2 != 0:
        raise cv.Invalid("Hex string must contain an even number of digits (each byte consists of two hex digits).")
    if not 4 <= len(value) <= 48:  # the sender handles at most 24 bytes
        raise cv.Invalid(f"Payload must be 2 to 24 bytes (4 to 48 hex characters), got {len(value)} characters")
    provided_crc = value[-2:]
    data_without_crc = value[:-2]
    expected_crc = _crc_of(data_without_crc)
    if provided_crc != expected_crc:
        raise cv.Invalid(f"CRC Checksum mismatch: provided {provided_crc}, expected {expected_crc} (Payload: {value})")
    return value

CONFIG_SCHEMA = output.BINARY_OUTPUT_SCHEMA.extend({
    cv.GenerateID(): cv.declare_id(GDoorBusWrite),
    cv.Required(CONF_NAME): cv.string,
    cv.Required("gdoor_id"): cv.use_id(GdoorComponent),
    cv.Required(CONF_PAYLOAD): cv.All(
        cv.string,
        validate_payload_with_crc
    ),
    cv.Optional(CONF_TX_EVENT_ID): cv.use_id(GDoorBusEvent),
    cv.Optional(CONF_TX_EVENT_TYPE, default="press"): cv.string_strict,
}).extend(cv.COMPONENT_SCHEMA)


def _final_validate(config):
    if CONF_TX_EVENT_ID not in config:
        return config
    full_config = fv.full_config.get()
    event_path = full_config.get_path_for_id(config[CONF_TX_EVENT_ID])[:-1]
    allowed = event_types_for(full_config.get_config_for_path(event_path))
    if config[CONF_TX_EVENT_TYPE] not in allowed:
        raise cv.Invalid(
            f"tx_event_type '{config[CONF_TX_EVENT_TYPE]}' is not one of the event's types: {allowed}",
            path=[CONF_TX_EVENT_TYPE],
        )
    return config


FINAL_VALIDATE_SCHEMA = _final_validate


async def to_code(config):
    parent = await cg.get_variable(config["gdoor_id"])
    var = cg.new_Pvariable(config[cv.GenerateID()])
    await cg.register_component(var, config)
    await output.register_output(var, config)
    cg.add(var.set_parent(parent))
    cg.add(var.set_payload(config[CONF_PAYLOAD]))
    if CONF_TX_EVENT_ID in config:
        tx_event = await cg.get_variable(config[CONF_TX_EVENT_ID])
        cg.add(var.set_tx_event(tx_event))
        cg.add(var.set_tx_event_type(config[CONF_TX_EVENT_TYPE]))