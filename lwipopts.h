#pragma once

// ---------------------------------------------------------------------------
// lwIP configuration for Pico W / bare-metal (no RTOS)
// This file must live at the project root so lwIP finds it via a bare
// #include "lwipopts.h" without any directory prefix.
// ---------------------------------------------------------------------------

// ---- Core: no RTOS, no socket/netconn APIs --------------------------------
#define NO_SYS                      1
#define LWIP_SOCKET                 0
#define LWIP_NETCONN                0

// ---- Protocols needed by this application ---------------------------------
#define LWIP_TCP                    1
#define LWIP_UDP                    1
#define LWIP_DHCP                   1
#define LWIP_DNS                    0   // broker is given as dotted-decimal IP
#define LWIP_ICMP                   1

// ---- Memory ---------------------------------------------------------------
#define MEM_SIZE                    4000
#define MEM_ALIGNMENT               4
#define MEMP_NUM_TCP_SEG            32
#define MEMP_NUM_ARP_QUEUE          10
#define PBUF_POOL_SIZE              24
#define TCP_MSS                     1460
#define TCP_WND                     (4 * TCP_MSS)
#define TCP_SND_BUF                 (4 * TCP_MSS)
#define TCP_SND_QUEUELEN            ((4 * (TCP_SND_BUF) + (TCP_MSS - 1)) / (TCP_MSS))

// ---- Timer pool -----------------------------------------------------------
// CRITICAL: Without this the firmware hard-faults at mqtt_client_connect
// when it tries to register the MQTT keep-alive timer into a full pool.
#define MEMP_NUM_SYS_TIMEOUT        (LWIP_NUM_SYS_TIMEOUT_INTERNAL + 1)

// ---- MQTT tunables --------------------------------------------------------
#define MQTT_REQ_MAX_IN_FLIGHT      5
#define MQTT_OUTPUT_RINGBUF_SIZE    512
#define MQTT_VAR_HEADER_BUFFER_LEN  128

// ---- Misc -----------------------------------------------------------------
#define LWIP_STATS                  0
#define LWIP_NETIF_STATUS_CALLBACK  1
#define LWIP_NETIF_LINK_CALLBACK    1
#define LWIP_CHKSUM_ALGORITHM       3
