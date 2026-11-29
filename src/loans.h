#ifndef LOANS_H
#define LOANS_H

extern char loan_collection_lines[2][10][80];

int show_loan_collection(void);

extern char loan_result_lines[6][40];

extern char loan_offer_lines[5][6][40];
extern char loan_repayment_due_lines[6][40];
void show_loan_offer(void);

#endif
