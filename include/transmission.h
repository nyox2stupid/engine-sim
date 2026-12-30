#ifndef ATG_ENGINE_SIM_TRANSMISSION_H
#define ATG_ENGINE_SIM_TRANSMISSION_H

#include "vehicle.h"
#include "engine.h"
#include "scs.h"

class Transmission {
    public:
        struct Parameters {
            int GearCount;
            const double *GearRatios;
            double MaxClutchTorque;
        };

    public:
        Transmission();
        ~Transmission();

        void initialize(const Parameters &params);
        void update(double dt);
        void addToSystem(
            atg_scs::RigidBodySystem *system,
            atg_scs::RigidBody *rotatingMass,
            Vehicle *vehicle,
            Engine *engine);
        void changeGear(int newGear);
        inline int getGear() const { return m_gear; }
        inline int getGearCount() const { return m_gearCount; }
        inline double getGearRatio() const {
            if (m_externalGearRatioActive) return m_externalGearRatio;
            if (m_gear == -2) return -m_gearRatios[0]; // Reverse uses first-gear reduction.
            return (m_gear >= 0 && m_gear < m_gearCount) ? m_gearRatios[m_gear] : 0.0;
        }
        inline void setExternalGearRatio(double ratio) {
            m_externalGearRatio = ratio;
            m_externalGearRatioActive = true;
        }
        inline void clearExternalGearRatio() { m_externalGearRatioActive = false; }
        inline void setExternalMaxClutchTorque(double torque) {
            if (torque > 0.0) {
                m_externalMaxClutchTorque = torque;
                m_externalMaxClutchTorqueActive = true;
            }
        }
        inline void clearExternalMaxClutchTorque() { m_externalMaxClutchTorqueActive = false; }
        inline void setClutchPressure(double pressure) { m_clutchPressure = pressure; }
        inline double getClutchPressure() const { return m_clutchPressure; }
        // Torque delivered through the clutch to the gearbox, in N m.
        inline double getClutchTorque() const { return m_clutchConstraint.F_t[0][0]; }
        inline double getClutchOutputTorque() const {
            return (m_vehicle != nullptr)
                ? -getClutchTorque() * getGearRatio() * m_vehicle->getDiffRatio()
                : 0.0;
        }

    protected:
        atg_scs::ClutchConstraint m_clutchConstraint;
        atg_scs::RigidBody *m_rotatingMass;
        Vehicle *m_vehicle;

        int m_gear;
        int m_newGear;
        int m_gearCount;
        double *m_gearRatios;
        double m_maxClutchTorque;
        double m_clutchPressure;
        double m_externalGearRatio;
        bool m_externalGearRatioActive;
        double m_externalMaxClutchTorque;
        bool m_externalMaxClutchTorqueActive;
};

#endif /* ATG_ENGINE_SIM_TRANSMISSION_H */
