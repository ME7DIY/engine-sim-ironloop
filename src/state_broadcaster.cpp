#include "../include/state_broadcaster.h"

#include <cstdio>
#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

StateBroadcaster::StateBroadcaster() {
    m_initialized = false;
    m_wsaInitialized = false;
    m_socket = -1;
    std::memset(m_destinationStorage, 0, sizeof(m_destinationStorage));
}

StateBroadcaster::~StateBroadcaster() {
    shutdown();
}

bool StateBroadcaster::initialize(const char *host, uint16_t port) {
    if (m_initialized) {
        return true;
    }

#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        return false;
    }

    m_wsaInitialized = true;
    const SOCKET socketHandle = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socketHandle == INVALID_SOCKET) {
        WSACleanup();
        m_wsaInitialized = false;
        return false;
    }

    m_socket = static_cast<intptr_t>(socketHandle);
#else
    const int socketHandle = socket(AF_INET, SOCK_DGRAM, 0);
    if (socketHandle < 0) {
        return false;
    }

    m_socket = static_cast<intptr_t>(socketHandle);
#endif

    sockaddr_in *destination = reinterpret_cast<sockaddr_in *>(m_destinationStorage);
    std::memset(destination, 0, sizeof(sockaddr_in));
    destination->sin_family = AF_INET;
    destination->sin_port = htons(port);

    if (inet_pton(AF_INET, host, &destination->sin_addr) != 1) {
        shutdown();
        return false;
    }

    m_initialized = true;
    return true;
}

void StateBroadcaster::shutdown() {
    if (!m_initialized) {
        return;
    }

#ifdef _WIN32
    if (m_socket != static_cast<intptr_t>(INVALID_SOCKET)) {
        closesocket(static_cast<SOCKET>(m_socket));
        m_socket = static_cast<intptr_t>(INVALID_SOCKET);
    }

    if (m_wsaInitialized) {
        WSACleanup();
        m_wsaInitialized = false;
    }
#else
    if (m_socket >= 0) {
        close(static_cast<int>(m_socket));
        m_socket = -1;
    }
#endif

    m_initialized = false;
}

void StateBroadcaster::sendEngineState(
    uint64_t timestampMs,
    uint64_t frame,
    double rpm,
    double throttle,
    double manifoldPressure,
    double intakeAfr,
    double exhaustO2,
    double combustionTempC,
    double intakeTempC)
{
    if (!m_initialized) {
        return;
    }

    char payload[512];
    const int payloadLength = std::snprintf(
        payload,
        sizeof(payload),
        "{\"schema_version\":1,\"timestamp_ms\":%llu,\"frame\":%llu,\"engine\":{\"rpm\":%.3f,\"throttle\":%.6f,\"manifold_pressure\":%.3f,\"intake_afr\":%.3f,\"exhaust_o2\":%.6f,\"combustion_temp_c\":%.3f,\"intake_temp_c\":%.3f}}",
        static_cast<unsigned long long>(timestampMs),
        static_cast<unsigned long long>(frame),
        rpm,
        throttle,
        manifoldPressure,
        intakeAfr,
        exhaustO2,
        combustionTempC,
        intakeTempC);

    if (payloadLength <= 0) {
        return;
    }

    const int bytesToSend =
        (payloadLength < static_cast<int>(sizeof(payload)))
        ? payloadLength
        : static_cast<int>(sizeof(payload) - 1);

#ifdef _WIN32
    const SOCKET socketHandle = static_cast<SOCKET>(m_socket);
#else
    const int socketHandle = static_cast<int>(m_socket);
#endif
    const sockaddr_in *destination = reinterpret_cast<const sockaddr_in *>(m_destinationStorage);

    sendto(
        socketHandle,
        payload,
        bytesToSend,
        0,
        reinterpret_cast<const sockaddr *>(destination),
        sizeof(sockaddr_in));
}
