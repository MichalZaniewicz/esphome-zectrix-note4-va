# Note 4 e-paper UI: screen model, refresh policy and skins.
#
#   note4_ui:
#     id: ui
#     display_id: epd      # optional when there is a single display
#     cpu_min_mhz: 80      # optional: let the CPU drop to this when idle (ESP-IDF
#                          # dynamic frequency scaling); omit to stay at full speed.
#                          # Also what allows light sleep (set_light_sleep).
#
# Skins are added from YAML (base/skins/<id>.yaml) with
# id(ui).add_skin(new note4_ui::PaperSkin(...)) in an on_boot lambda.
import esphome.codegen as cg
from esphome.components import display
import esphome.config_validation as cv
from esphome.components.esp32 import add_idf_sdkconfig_option
from esphome.const import CONF_DISPLAY_ID, CONF_ID

CONF_CPU_MIN_MHZ = "cpu_min_mhz"

CODEOWNERS = []
# note4_ui.h includes font.h, and every skin brings its own font: entries.
DEPENDENCIES = ["display", "font"]

note4_ui_ns = cg.esphome_ns.namespace("note4_ui")
Note4UI = note4_ui_ns.class_("Note4UI", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(Note4UI),
        cv.GenerateID(CONF_DISPLAY_ID): cv.use_id(display.Display),
        # Here rather than in a component of its own: every Note 4 config loads
        # note4_ui, and a new component would break configs that list theirs.
        cv.Optional(CONF_CPU_MIN_MHZ): cv.one_of(40, 80, 160, int=True),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    disp = await cg.get_variable(config[CONF_DISPLAY_ID])
    cg.add(var.set_display(disp))
    if CONF_CPU_MIN_MHZ in config:
        add_idf_sdkconfig_option("CONFIG_PM_ENABLE", True)
        # Light sleep from the FreeRTOS idle task (Note4UI::set_light_sleep).
        # Nothing sleeps until it is asked for.
        add_idf_sdkconfig_option("CONFIG_FREERTOS_USE_TICKLESS_IDLE", True)
        cg.add_define("USE_NOTE4_PM")
        cg.add(var.set_cpu_min_mhz(config[CONF_CPU_MIN_MHZ]))
