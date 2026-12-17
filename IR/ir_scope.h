#ifndef IR_SCOPE_H
#define IR_SCOPE_H
#define IR_PAGE 1710
int ir_replay(unsigned slot);
void ir_tick(void);
char *ir_request(const char *request);
#endif
