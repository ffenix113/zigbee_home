#pragma once

// Version "bouton poussoir" pour thermostat Aldes 35700023 :
// chaque commande ON recue = un appui (avec reveil de l'ecran si besoin),
// puis l'etat repasse tout seul a OFF.

#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/atomic.h>

#include <zb_zcl_common.h>

#include "types.hpp"

namespace zbhome
{
    namespace components
    {
        struct PulseWork
        {
            struct k_work work;
            const struct gpio_dt_spec *pin;
            uint8_t endpoint;
            atomic_t pending; // nombre d'appuis en attente
        };

        class OnOff : public zbhome::types::ZCLCommandHandler
        {
        public:
            OnOff(const struct gpio_dt_spec pin, const uint32_t button) : m_pin(pin), m_button(button) {};
            bool setup() override;
            void zclSetAttrValue(zb_zcl_set_attr_value_param_t *setAttrValueParam);

        private:
            const struct gpio_dt_spec m_pin = {};
            const uint32_t m_button = 0; // non utilise dans cette version
            PulseWork m_work = {};
        };
    }
}
