import re
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import event
from esphome.const import CONF_ID
from .. import DOMAIN, GdoorComponent, gdoor_esphome_ns, GDOOR_BUSDATA_VALIDATOR

CODEOWNERS = ["@dtill"]
DEPENDENCIES = [DOMAIN]

CONF_FILTER_ACTION = "action"
CONF_FILTER_SOURCE = "source"
CONF_FILTER_DESTINATION = "destination"
CONF_FILTER_TYPE = "type"
CONF_FILTER_EVENT_TYPE = "filter_event_type"

_HEX_ADDR_RE = re.compile(r'^[0-9A-Fa-f]{6}$')

GDoorBusEvent = gdoor_esphome_ns.class_("GDoorBusEvent", event.Event, cg.Component)


def validate_hex_address(value):
    value = cv.string_strict(value).strip().upper()
    if not _HEX_ADDR_RE.match(value):
        raise cv.Invalid(f"Address must be exactly 6 hex characters, got '{value}'")
    return value


def validate_event_config(config):
    busdata = config.get("busdata", {})
    explicit_types = config.get("event_types", [])
    has_structured = any(
        config.get(k) for k in [CONF_FILTER_ACTION, CONF_FILTER_SOURCE,
                                  CONF_FILTER_DESTINATION, CONF_FILTER_TYPE]
    )

    if not busdata and not explicit_types and not has_structured:
        raise cv.Invalid(
            "Provide 'busdata' with at least one entry, structured "
            "filters (action, source, destination, type), or 'event_types' "
            "(for TX-only events linked via tx_event_id on an output)"
        )
    if busdata and explicit_types:
        for key in busdata:
            if key not in explicit_types:
                raise cv.Invalid(
                    f"busdata key '{key}' is not listed in event_types. "
                    f"Add it, or remove event_types to auto-derive from busdata keys."
                )
    return config


CONFIG_SCHEMA = cv.All(
    event.event_schema(GDoorBusEvent).extend({
        cv.Required("gdoor_id"): cv.use_id(GdoorComponent),
        cv.Optional("event_types"): cv.ensure_list(cv.string_strict),
        cv.Optional("busdata", default={}): cv.Schema({
            cv.string_strict: cv.ensure_list(GDOOR_BUSDATA_VALIDATOR),
        }),
        cv.Optional(CONF_FILTER_ACTION): cv.string_strict,
        cv.Optional(CONF_FILTER_SOURCE): validate_hex_address,
        cv.Optional(CONF_FILTER_DESTINATION): validate_hex_address,
        cv.Optional(CONF_FILTER_TYPE): cv.string_strict,
        cv.Optional(CONF_FILTER_EVENT_TYPE, default="press"): cv.string_strict,
    }).extend(cv.COMPONENT_SCHEMA),
    validate_event_config,
)


async def to_code(config):
    parent = await cg.get_variable(config["gdoor_id"])
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    busdata = config.get("busdata", {})
    explicit_types = config.get("event_types", [])
    has_structured = any(
        config.get(k) for k in [CONF_FILTER_ACTION, CONF_FILTER_SOURCE,
                                  CONF_FILTER_DESTINATION, CONF_FILTER_TYPE]
    )

    if explicit_types:
        event_types = explicit_types
    elif busdata:
        event_types = list(busdata.keys())
    elif has_structured:
        event_types = [config[CONF_FILTER_EVENT_TYPE]]
    else:
        event_types = ["press"]

    await event.register_event(var, config, event_types=event_types)

    cg.add(var.set_parent(parent))
    cg.add(parent.register_bus_listener(var))

    for event_type_name, payloads in busdata.items():
        for payload in payloads:
            cg.add(var.add_busdata(payload, event_type_name))

    if CONF_FILTER_ACTION in config:
        cg.add(var.set_filter_action(config[CONF_FILTER_ACTION]))
    if CONF_FILTER_SOURCE in config:
        cg.add(var.set_filter_source(config[CONF_FILTER_SOURCE]))
    if CONF_FILTER_DESTINATION in config:
        cg.add(var.set_filter_destination(config[CONF_FILTER_DESTINATION]))
    if CONF_FILTER_TYPE in config:
        cg.add(var.set_filter_type(config[CONF_FILTER_TYPE]))
    if has_structured:
        cg.add(var.set_filter_event_type(config[CONF_FILTER_EVENT_TYPE]))
