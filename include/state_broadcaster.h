#ifndef ATG_ENGINE_SIM_STATE_BROADCASTER_H
#define ATG_ENGINE_SIM_STATE_BROADCASTER_H

#include <cstdint>

class StateBroadcaster {
    public:
        StateBroadcaster();
        ~StateBroadcaster();

        bool initialize(const char *host = "127.0.0.1", uint16_t port = 5555);
        void shutdown();

        bool isInitialized() const { return m_initialized; }

        void sendEngineState(
            uint64_t timestampMs,
            uint64_t frame,
            double rpm,
            double throttle,
            double manifoldPressure,
            double intakeAfr,
            double exhaustO2,
            double combustionTempC,
            double intakeTempC);

    private:
        bool m_initialized;
        bool m_wsaInitialized;
        intptr_t m_socket;
        uint8_t m_destinationStorage[32];
};

#endif /* ATG_ENGINE_SIM_STATE_BROADCASTER_H */
