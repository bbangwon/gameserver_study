#pragma once
#include "session.h"

typedef struct sockaddr_in	type_sockadr;

typedef struct cqueues{
    struct cqueues* next;
    unsigned int index;
    char query[1024];
} t_cir_queue;

#define CIRQUE_SIZE 1024

void db_load_itemList(void *con);
void db_load_npcList(void *con);
void db_load_expList(void *con);
void db_load_skillList(void *con);

int db_user_auth(char *userid, char *passwd, int passlen, void *conn, type_session *c);
int db_chk_lvup(void * cc,void * con);

type_sockadr * db_ret_udpsock(int idx);
int db_ret_udpLen(int idx);

char * db_ret_tcpip(int idx);
short db_ret_tcpport(int idx);
short db_save_all(void * chrr,void * conns);

short db_item_buy(void *chr, unsigned short invidx);
short db_item_sell(void *chrr, char *data);
short db_item_pick(void *chr, unsigned short invidx);
short db_item_wear(void *chr, unsigned char invidx, unsigned char eqidx);
short db_item_pos(void *chr, unsigned char sidx, unsigned char didx);
short db_item_trade(void *schr, void *tchr, char *sChange, char *tChange);
short db_item_warepos(void *chr, unsigned char invidx, unsigned char wareidx);
short db_levelup(void *chr);
short db_save_exp_money(void *chr);
short db_set_skill(void *chr, unsigned char skidx);

int db_enque_qry(char * qry);

void* Thread_db(void *arg);