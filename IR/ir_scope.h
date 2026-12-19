#ifndef IR_SCOPE_H
#define IR_SCOPE_H
#define IR_PAGE 1710
unsigned ir_saved(unsigned channel);
int ir_replay(unsigned slot);
void ir_learn_service(void);
void ir_tick(void);
char *ir_request(const char *request);
#endif
