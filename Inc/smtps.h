#pragma once
unsigned smtp_port(void);
int smtps_start(void);
void smtps_poll(void);
extern int smtps_busy;
extern char smtps_log[512];
int smtp_hostname(const char *);
