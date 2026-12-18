/*
 * eth.h
 *
 *  Created on: 31 lip 2017
 *      Author: VA
 */

#ifndef ETH_H_
#define ETH_H_

unsigned char ETHADDRESS[6];
unsigned long IPADDRESS;
unsigned long NETMASK;
unsigned long GATEWAY;
unsigned short PORT;

unsigned long ip_addr_dest;

#define _IloscPowtARP    4

#define IPDOT(a,b,c,d)	((a<<24)|(b<<16)|(c<<8)|(d))
#define HTONS(s)		((s<<8) | (s>>8))
#define HTONL(l)		((l<<24) | ((l&0x00FF0000l)>>8) | ((l&0x0000FF00l)<<8) | (l>>24))

#define HTTP_task_LEN	8             //(HTTP_task_LEN-3):IPGSM     (HTTP_task_LEN-2):SMTP     (HTTP_task_LEN-1):HTTPS
#define HTTP_CACHE_TIME_TO_LIVE	6
#define _SIZE__Cgi_Query         500    //  maksymalny rozmiar wpisywanych danych w 1 pakiecie zapytania GET


#define _MEMORY_fopen  0                  // rozmiar pamieci na f_open
#define  NETSTACK_BUFFERSIZE		2900    // rozmiar pamieci na pakiet
#define _SIZE__Net_pam_podr         600    //  romiar pamieci podrecznej dla obslugo stosu


#define _Net_stack_start       HTTP_task_LEN * _MEMORY_fopen     // pamiec na pakiet odebrany i wysylany len: NETSTACK_BUFFERSIZE
#define _Net_pam_podr          _Net_stack_start + NETSTACK_BUFFERSIZE  // pamiec podreczna na TCP/IP  len: _SIZE__Net_pam_podr


#define _SIZE_Operation_DATA_SRAM     HTTP_task_LEN * _MEMORY_fopen + NETSTACK_BUFFERSIZE + _SIZE__Net_pam_podr
unsigned char Operation_DATA_SRAM[_SIZE_Operation_DATA_SRAM] __attribute__((aligned(4)));


unsigned long Adr_Net_retrans;    unsigned char buf_retrans[(NETSTACK_BUFFERSIZE/2)+500];
unsigned char buf_retrans2[NETSTACK_BUFFERSIZE/2];


char debug_,debug_smtp,debug_smtp_esp;   volatile int replay_packet[HTTP_task_LEN]; int replay_mail;    unsigned short select_HTML;
unsigned char ux;  int s1,s2,ss3;
unsigned char dhcp_query_stan;
unsigned short PORT_MAIL_S;
char liczba_arp;  int retremail;

#define  _Len_multiple_GET_query  88
#define HTTPS_CACHE_TIME_TO_LIVE	5
struct HTTP_query
{
   uint8_t  vit;
   uint16_t port;
   uint32_t	seq;
   uint32_t	ack;
   uint8_t  kup;    // na jakim etapie http
   uint32_t wsk;    //nr strony wyswietlanej
   uint8_t  txt_jpg;
   uint8_t get_query[_Len_multiple_GET_query];  // ograniczenie  dlugosc( n_term001shi=v_term001shi   ) <_Len_multiple_GET_query  dla GET > niz 1 pakiet
   uint8_t name_jpg[20];
};
struct HTTP_query HTTP[HTTP_task_LEN];

int ni;   int http_wstrz, port_ux;

 char *WskPage[HTTP_task_LEN];  int WskPagesFrag[HTTP_task_LEN];


struct __attribute__ ((packed))  netEthAddr
{
	unsigned char addr[6];
};

struct __attribute__ ((packed))  netEthHeader
{
	struct netEthAddr dest;
	struct netEthAddr src;
	unsigned short type;
};

struct __attribute__ ((packed))  netIpHeader1
 {
	unsigned char		a;
	unsigned char		b;
	unsigned short	    c;
	unsigned long	    d;
	unsigned char		e;
	unsigned long	    f;
	unsigned short	    g;

};

struct __attribute__ ((packed)) ArpEntry
{
	unsigned long ipaddr;			///< remote-note IP address
	struct netEthAddr ethaddr;	///< remote-node ethernet (hardware/mac) address
	unsigned char time;				///< time to live (in ARP table); this is decremented by arpTimer()
};

#define ARP_TABLE_SIZE	15
#define ARP_CACHE_TIME_TO_LIVE	100

struct ArpEntry ArpMyAddr;		///< my local interface information (IP and MAC address)
struct ArpEntry ArpTable[ARP_TABLE_SIZE];	///< ARP table of matched IP<->MAC associations

#define ETH_HEADER_LEN	14

#define ETHTYPE_ARP 0x0806
#define ETHTYPE_IP  0x0800
#define ETHTYPE_IP6 0x86dd

// The ARP header
struct  __attribute__ ((packed)) netArpHeader
{
	uint16_t	hwtype;
	uint16_t	protocol;
	uint8_t		hwlen;
	uint8_t		protolen;
	uint16_t	opcode;
	struct		netEthAddr shwaddr;
	uint32_t	sipaddr;
	struct		netEthAddr dhwaddr;
	uint32_t	dipaddr;
};

#define ARP_OPCODE_REQUEST	1
#define ARP_OPCODE_REPLY	2
#define ARP_HWTYPE_ETH		1

// The IP header
struct  __attribute__ ((packed)) netIpHeader
{
	uint8_t		vhl;
	uint8_t		tos;
	uint16_t	len;
	uint16_t	ipid;
	uint16_t	ipoffset;
	uint8_t		ttl;
	uint8_t		proto;
	uint16_t	ipchksum;
	uint32_t	srcipaddr;
	uint32_t	destipaddr;
};
#define IP_HEADER_LEN	20

#define IP_PROTO_ICMP	1
#define IP_PROTO_TCP	6
#define IP_PROTO_UDP	17

// The ICMP header
struct  __attribute__ ((packed)) netIcmpHeader
{
	uint8_t		type;
	uint8_t		icode;
	uint16_t	icmpchksum;
	uint16_t	id;
	uint16_t	seqno;
};
#define ICMP_HEADER_LEN	8

#define ICMP_TYPE_ECHOREPLY		0
#define ICMP_TYPE_ECHOREQUEST	8

// The UDP header
struct  __attribute__ ((packed)) netUdpHeader
{
	uint16_t	srcport;
	uint16_t	destport;
	uint16_t	udplen;
	uint16_t	udpchksum;
};
#define UDP_HEADER_LEN	8

// The TCP header
struct  __attribute__ ((packed)) netTcpHeader
{
	uint16_t	srcport;
	uint16_t	destport;
	uint32_t	seqno;
	uint32_t	ackno;
	uint8_t		headlen;
	uint8_t		flags;
	uint16_t	wnd;
	uint16_t	tcpchksum;
	uint16_t	urgp;
	uint8_t		optdata[4*3];
};
#define TCP_HEADER_LEN	20

#define TCP_FLAGS_FIN	0x01
#define TCP_FLAGS_SYN	0x02
#define TCP_FLAGS_RST	0x04
#define TCP_FLAGS_PSH	0x08
#define TCP_FLAGS_ACK	0x10
#define TCP_FLAGS_URG	0x20

// Ethernet/ARP header


// Ethernet/IP header
struct  __attribute__ ((packed)) netEthIpHeader
{
	struct netEthHeader eth;
	struct netIpHeader  ip;
};

// The IP header
typedef struct netIpHeader ip_hdr;

// The IP/TCP headers
typedef struct __attribute__ ((packed))
{
	struct netIpHeader  ip;
	struct netTcpHeader tcp;
} tcpip_hdr;

// The IP/ICMP headers
typedef struct  __attribute__ ((packed)){
	struct netIpHeader  ip;
	struct netIcmpHeader icmp;
} icmpip_hdr;


// The UDP and IP headers
typedef struct  __attribute__ ((packed)){
	struct netIpHeader  ip;
	struct netUdpHeader udp;
} udpip_hdr;


struct  __attribute__ ((packed)) ipConfig				///< IP addressing/configuration structure
{
	uint32_t ip;			///< IP address
	uint32_t netmask;		///< netmask
	uint32_t gateway;		///< gateway IP address
};

struct ipConfig IpMyConfig;

/*typedef struct __attribute__ ((packed))
   {
	unsigned char		a;
	unsigned char		b;
	unsigned short	    c;
	unsigned long	    d;
	unsigned char		e;
	unsigned long	    f;
	unsigned short	    g;

   } netIpHeader1;

   netIpHeader1 netIpHeader;*/


struct   __attribute__ ((packed))  netEthArpHeader
{
	struct netEthHeader eth;
	struct netArpHeader arp;
};


struct    __attribute__ ((packed))  netBootpHeader
{
	uint8_t		op;			///< Message op-code / message type
	uint8_t		htype;		///< Hardware address type   (Ethernet=1)
	uint8_t		hlen;		///< Hardware address length (Ethernet=6 byte MAC addr)
	uint8_t		hops;		///< hop count (client set to zero)
	uint32_t	xid;		///< Transaction ID (randomly chosen by client, must remain same)
	uint16_t	secs;		///< Seconds elapsed since DHCP negotiation began (filled by client)
	uint16_t	flags;		///< Flags
	uint32_t	ciaddr;		///< Client IP address (filled only if already bound, renewing, or rebinding)
	uint32_t	yiaddr;		///< 'Your' IP address (client)
	uint32_t	siaddr;		///< Server IP address
	uint32_t	giaddr;		///< Gateway IP address
	uint8_t		chaddr[16];	///< Client Hardware Address
	uint8_t		sname[64];	///< Server Host Name
	uint8_t		file[128];	///< Boot file name (null-term string)
};

struct   __attribute__ ((packed))   netDhcpHeader
{
	struct netBootpHeader bootp;	///< BOOTP header
	uint32_t	cookie;				///< magic cookie value
	uint8_t		options[80];			///< DHCP options
};


struct   __attribute__ ((packed))   netDnsHeader
{
	uint16_t	id;
	uint16_t	code;
	uint16_t	qdcount;
	uint16_t	ancount;
	uint16_t	nscount;
	uint16_t	arcount;
};

#define DNS_HEADER_LEN	12
#define DNS_CLIENT_PORT			5300
#define DNS_SERVER_PORT			53


#define DHCP_HEADER_LEN			240	///< length of DHCP header not including options

#define DHCP_UDP_SERVER_PORT	67	///< UDP port where DHCP requests should be sent
#define DHCP_UDP_CLIENT_PORT	68	///< UDP port clients will receive DHCP replies


#define DHCP_OPT_PAD			0	///< token padding value (make be skipped)
#define DHCP_OPT_NETMASK		1	///< subnet mask client should use (4 byte mask)
#define DHCP_OPT_ROUTERS		3	///< routers client should use (IP addr list)
#define DHCP_OPT_TIMESERVERS	4	///< time servers client should use (IP addr list)
#define DHCP_OPT_NAMESERVERS	5	///< name servers client should use (IP addr list)
#define DHCP_OPT_DNSSERVERS		6	///< DNS servers client should use (IP addr list)
#define DHCP_OPT_HOSTNAME		12	///< host name client should use (string)
#define DHCP_OPT_DOMAINNAME		15	///< domain name client should use (string)
#define DHCP_OPT_REQUESTEDIP	50	///< IP address requested by client (IP address)
#define DHCP_OPT_LEASETIME		51	///< DHCP Lease Time (uint32 seconds)
#define DHCP_OPT_DHCPMSGTYPE	53	///< DHCP message type (1 byte)
#define DHCP_OPT_SERVERID		54	///< Server Identifier (IP address)
#define DHCP_OPT_PARAMREQLIST	55	///< Paramerter Request List (n OPT codes)
#define DHCP_OPT_RENEWALTIME	58	///< DHCP Lease Renewal Time (uint32 seconds)
#define DHCP_OPT_REBINDTIME		59	///< DHCP Lease Rebinding Time (uint32 seconds)
#define DHCP_OPT_END			255 ///< token end value (marks end of options list)

#define DHCP_MSG_DHCPDISCOVER	1	///< DISCOVER is broadcast by client to solicit OFFER from any/all DHCP servers.
#define DHCP_MSG_DHCPOFFER		2	///< OFFER(s) are made to client by server to offer IP address and config info.
#define DHCP_MSG_DHCPREQUEST	3	///< REQUEST is made my client in response to best/favorite OFFER message.
#define DHCP_MSG_DHCPDECLINE	4	///< DECLINE may be sent by client to server to indicate IP already in use.
#define DHCP_MSG_DHCPACK		5	///< ACK is sent to client by server in confirmation of REQUEST, contains config and IP.
#define DHCP_MSG_DHCPNAK		6	///< NAK is sent to client by server to indicate problem with REQUEST.
#define DHCP_MSG_DHCPRELEASE	7	///< RELEASE is sent by client to server to relinquish DHCP lease on IP address, etc.
#define DHCP_MSG_DHCPINFORM		8	///< INFORM is sent by client to server to request config info, IP address configured locally.

#define BOOTP_HEADER_LEN		236	///< length of BOOTP header not including options

#define BOOTP_OP_BOOTREQUEST	1	///< BOOTP Request operation (message from client to server)
#define BOOTP_OP_BOOTREPLY		2	///< BOOTP Reply operation (message from server to client)

#define BOOTP_HTYPE_ETHERNET	1
#define BOOTP_HLEN_ETHERNET		6

// global variables
uint32_t DhcpServerIP;		///< IP address of the DHCP server that offered lease
uint32_t DhcpTransactID;	///< Unique transaction ID that identifies DHCP request/replies
uint32_t DhcpLeaseTime;		///< Number of seconds left in DHCP lease

#define Eth_data    ETH_HEADER_LEN + IP_HEADER_LEN + TCP_HEADER_LEN

#endif /* ETH_H_ */
