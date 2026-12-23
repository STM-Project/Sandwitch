#pragma once
void queue_email_test(void);
#define SMTP_WAIT "SMTPS Test oczekuje na wyslanie"
unsigned smtp_port(void);
int smtps_start(void);
void smtps_poll(void);
extern int smtps_busy;
extern char smtps_log[512];
int smtp_hostname(const char *);
void firebaseYieldIdle(void);
