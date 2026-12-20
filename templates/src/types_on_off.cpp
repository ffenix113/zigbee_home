#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

#ifdef __cplusplus
extern "C"
{
#endif
#include <zboss_api.h>
#include <zcl/zb_zcl_on_off.h>
#include <zigbee/zigbee_error_handler.h>
#include <zb_nrf_platform.h>
#ifdef __cplusplus
}
#endif

#include "types.hpp"
#include "types_on_off.hpp"

LOG_MODULE_REGISTER(on_off, LOG_LEVEL_INF);

// ---------------------------------------------------------------
// Reglages a verifier sur le thermostat
// ---------------------------------------------------------------
#define APPUI_MS 150          // duree d'un appui
#define PAUSE_MS 400          // pause entre deux appuis
#define ECRAN_ALLUME_MS 5000  // l'ecran reste allume combien de temps apres un appui ?
#define POLL_MS 2000          // le module releve ses messages toutes les 2 s

namespace
{
    K_THREAD_STACK_DEFINE(pulse_stack, 1024);
    struct k_work_q pulse_q;
    bool pulse_q_started = false;
    int64_t last_press_ms = -100000; // commun aux 2 boutons (meme ecran)

    void appui(const struct gpio_dt_spec *pin)
    {
        gpio_pin_set_dt(pin, 1);
        k_msleep(APPUI_MS);
        gpio_pin_set_dt(pin, 0);
        last_press_ms = k_uptime_get();
    }

    // Remet l'etat a OFF (execute dans le contexte de la pile Zigbee)
    void reset_attr(zb_uint8_t endpoint)
    {
        zb_uint8_t off = 0;
        zb_zcl_set_attr_val(endpoint, ZB_ZCL_CLUSTER_ID_ON_OFF, ZB_ZCL_CLUSTER_SERVER_ROLE,
                            ZB_ZCL_ATTR_ON_OFF_ON_OFF_ID, &off, ZB_FALSE);
    }

    // Tourne dans sa propre file : les 2 boutons ne s'appuient jamais en meme temps
    void pulse_handler(struct k_work *work)
    {
        auto *pw = CONTAINER_OF(work, zbhome::components::PulseWork, work);

        while (atomic_get(&pw->pending) > 0)
        {
            if (k_uptime_get() - last_press_ms > ECRAN_ALLUME_MS)
            {
                appui(pw->pin); // 1er appui : reveille l'ecran seulement
                k_msleep(PAUSE_MS);
            }
            appui(pw->pin);     // appui utile : +/- 0,5 degre
            atomic_dec(&pw->pending);
            k_msleep(PAUSE_MS);
            LOG_INF("Appui fait sur l'endpoint %d", pw->endpoint);
        }

        zigbee_schedule_callback(reset_attr, pw->endpoint);
    }
}

namespace zbhome
{
    namespace components
    {
        bool OnOff::setup()
        {
            if (!pulse_q_started)
            {
                k_work_queue_start(&pulse_q, pulse_stack, K_THREAD_STACK_SIZEOF(pulse_stack),
                                   K_PRIO_PREEMPT(10), NULL);
                zb_zdo_pim_set_long_poll_interval(POLL_MS);
                pulse_q_started = true;
            }

            gpio_pin_set_dt(&m_pin, 0); // optocoupleur au repos

            m_work.pin = &m_pin;
            m_work.endpoint = getEndpoint();
            atomic_set(&m_work.pending, 0);
            k_work_init(&m_work.work, pulse_handler);

            return zbhome::types::Component::setup();
        }

        void OnOff::zclSetAttrValue(zb_zcl_set_attr_value_param_t *setAttrValueParam)
        {
            if (setAttrValueParam->cluster_id != ZB_ZCL_CLUSTER_ID_ON_OFF ||
                setAttrValueParam->attr_id != ZB_ZCL_ATTR_ON_OFF_ON_OFF_ID)
            {
                return;
            }

            // Seul ON declenche un appui ; OFF est ignore
            if (!(bool)setAttrValueParam->values.data8)
            {
                return;
            }

            atomic_inc(&m_work.pending);
            k_work_submit_to_queue(&pulse_q, &m_work.work);
        }
    }
}
