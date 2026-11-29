#include <libpq-fe.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "db.h"
#include "item.h"
#include "npc.h"
#include "skill.h"
#include "publicInc.h"

static int exp_list[MAXUSERLEVEL+1];

static PGconn *connCHR;

static int cirQueLen=0, getPos=0, putPos=0, overPos=-1;
static t_cir_queue DBcircQue[CIRQUE_SIZE];

// 아이템 리스트를 데이터베이스에서 로드하는 함수
extern void db_load_itemList(void *con)
{
    int i;
    PGconn *conn;
    PGresult *result;

    char query[256];
    int rows;

    conn = (PGconn *)con;
    item_init();
    memset(query, 0, 256);
    sprintf(query, "SELECT * FROM ITEM");

    result = PQexec((PGconn *)conn, query);
    if(PQresultStatus(result) != PGRES_TUPLES_OK) {
        printf("db_load_itemList:%s\n", PQerrorMessage((PGconn *)conn));
        PQclear(result);
        return;
    }

    rows = PQntuples(result);
    if(rows == 0) {
        printf("db no item list found0\n");
        PQclear(result);
        return;
    }

    for(i = 0; i < rows; i++) {
        type_item item;
        item.is_init = 1;
        item.idx_type = (char)atoi(PQgetvalue(result, i, 0));
        item.item_no = (unsigned short)atoi(PQgetvalue(result, i, 1));        
        item.equip = (char)atoi(PQgetvalue(result, i, 2));
        item.item_type = (char)atoi(PQgetvalue(result, i, 3));
        item.req = (short)atoi(PQgetvalue(result, i, 4));
        item.pwr = (unsigned short)atoi(PQgetvalue(result, i, 5));
        item.range = (char)atoi(PQgetvalue(result, i, 6));
        item.itemclass = (char)atoi(PQgetvalue(result, i, 7));
        item.amount = (unsigned short)atoi(PQgetvalue(result, i, 8));
        item.coin = (unsigned short)atoi(PQgetvalue(result, i, 9));
        item.isbuy = 0;

        item_load(&item);
    }
    printf("아이템 총 %d 개 로드됨\n", rows);
    PQclear(result);
}

extern void db_load_npcList(void *con)
{
    PGconn *conn;
    PGresult *result;

    char query[256];
    char div, level, gtype, speed;
    short no;
    int rows;

    conn = (PGconn *)con;
    item_init();
    memset(query, 0, 256);
    sprintf(query, "SELECT * FROM npc");
    result = PQexec((PGconn *)conn, query);
    if(PQresultStatus(result) != PGRES_TUPLES_OK) {
        printf("db_load_npcList:%s\n", PQerrorMessage((PGconn *)conn));
        PQclear(result);
        return;
    }

    rows = PQntuples(result);
    if(rows == 0) {
        printf("db no npc list found0\n");
        PQclear(result);
        return;
    }

    for(int i = 0; i < rows; i++) {
        div = (char)atoi(PQgetvalue(result, i, 0));
        no = (short)atoi(PQgetvalue(result, i, 1));
        gtype = (char)atoi(PQgetvalue(result, i, 2));
        level = (char)atoi(PQgetvalue(result, i, 3));
        speed = (char)atoi(PQgetvalue(result, i, 4));
        npc_set_def(div, no, gtype, level, speed);
        if(div == 0)
            printf("NPC load no:%d gtpye:%d level:%d speed:%d\n", no, gtype, level, speed);
        else
            printf("MONSTER load no:%d gtpye:%d level:%d speed:%d\n", no, gtype, level, speed);
    }
    printf("NPC 총 %d 개 로드됨\n", rows);
    PQclear(result);
}

extern void db_load_expList(void *con)
{
    int lv;

    PGconn *conn;
    PGresult *result;
    char query[256];
    int rows;

    conn = (PGconn *)con;
    item_init();
    memset(query, 0, 256);
    sprintf(query, "SELECT * FROM exp ORDER BY lv ASC");

    result = PQexec((PGconn *)conn, query);
    if(PQresultStatus(result) != PGRES_TUPLES_OK) {
        printf("db_load_expList:%s\n", PQerrorMessage((PGconn *)conn));
        PQclear(result);
        return;
    }

    rows = PQntuples(result);
    if(rows == 0) {
        printf("db no exp list found0\n");
        PQclear(result);
        return;
    }

    for(int i = 0; i < rows; i++) {
        lv = atoi(PQgetvalue(result, i, 0));
        exp_list[lv]=atoi(PQgetvalue(result, i, 1));
        printf("레벨%d는 총 %d의 경험치가 있어야 %d로 레벨업 됨\n", lv, exp_list[lv], lv+1);
    }
    printf("EXP 총 %d 개 로드됨\n", rows);
    PQclear(result);
}

extern void db_load_skillList(void *con)
{
    int sktype, coin, skidx, rows, i;
    char *lvpwr, *lvupcost;
    PGconn *conn;
    PGresult *result;
    char query[256];

    conn = (PGconn *)con;
    memset(query, 0, 256);
    sprintf(query, "SELECT * FROM skilldef");

    result = PQexec((PGconn *)conn, query);
    if(PQresultStatus(result) != PGRES_TUPLES_OK) {
        printf("db_load_skillList:%s\n", PQerrorMessage((PGconn *)conn));
        PQclear(result);
        return;
    }

    rows = PQntuples(result);
    if(rows == 0) {
        printf("db no skill list found0\n");
        PQclear(result);
        return;
    }

    for(i = 0; i < rows; i++) {
        sktype = atoi(PQgetvalue(result, i, 0));
        skidx = atoi(PQgetvalue(result, i, 1));
        coin = atoi(PQgetvalue(result, i, 2));
        lvpwr = PQgetvalue(result, i, 3);
        lvupcost = PQgetvalue(result, i, 4);
        skill_defset(sktype, skidx, lvpwr, lvupcost, coin);
    }
    printf("Skill 총 %d 개 로드됨\n", rows);
    PQclear(result);
}

extern int db_user_auth(char *userid, char *passwd, int passlen, void *conn, type_session *c)
{
    int state, len;
    PGresult *result;
    char query[256];

    memset(query, 0, 256);
    sprintf(query, "SELECT passwd from userinfo WHERE userid='%s'", userid);
    result = PQexec((PGconn *)conn, query);
    if(PQresultStatus(result) != PGRES_TUPLES_OK) {
        printf("testXX%s\n", PQerrorMessage((PGconn *)conn));
        PQclear(result);
        return 0;
    }
    if(PQntuples(result) == 0) {
        printf("pgsql fail return value 0\n");
        PQclear(result);
        return 0;
    }
    len = strlen(PQgetvalue(result, 0, 0));
    if(passlen==len) {
        if(!strncmp(PQgetvalue(result, 0, 0), passwd, len)) { //인증 성공
            PQclear(result);
            memset(query, 0, 256);
            sprintf(query, "SELECT * FROM character WHERE userid='%s'", userid);

            result = PQexec((PGconn *)conn, query);
            if(PQresultStatus(result) != PGRES_TUPLES_OK) {
                printf("testXX%s\n", PQerrorMessage((PGconn *)conn));
                PQclear(result);
                return 0;
            }
            if(PQntuples(result) == 0) { //아이디에 해당하는 캐릭터가 없는 경우
                printf("pgsql fail return value 0\n");
                PQclear(result);
                return 0;
            }
            c->nLen = strlen(PQgetvalue(result, 0, 1)); // 캐릭터 이름 길이
            memcpy(&c->char_name[0], PQgetvalue(result, 0, 1), c->nLen); // NAME
            c->race = atoi(PQgetvalue(result, 0, 2)); // RACE
            c->sex = atoi(PQgetvalue(result, 0, 3)); // SEX
            c->nation = atoi(PQgetvalue(result, 0, 4)); // NATION

            c->str = atoi(PQgetvalue(result, 0, 5)); // STR
            c->dex = atoi(PQgetvalue(result, 0, 6)); // DEX
            c->intel = atoi(PQgetvalue(result, 0, 7)); // INTEL

            c->mana_c = atoi(PQgetvalue(result, 0, 8)); // MANA_C
            c->hp_c = atoi(PQgetvalue(result, 0, 9)); // HP_C
            c->exp = atoi(PQgetvalue(result, 0, 10)); // EXP
            c->level = atoi(PQgetvalue(result, 0, 11)); // LEVEL
            c->lvpoint = atoi(PQgetvalue(result, 0, 12)); // LVPOINT
            c->skexp = atoi(PQgetvalue(result, 0, 13)); // SKEXP

            c->jobno = atoi(PQgetvalue(result, 0, 14)); // JOBNO
            c->classno = atoi(PQgetvalue(result, 0, 15)); // CLASSNO
            c->classlevel = atoi(PQgetvalue(result, 0, 16)); // CLASSLEVEL
            c->worldmap = atoi(PQgetvalue(result, 0, 17)); // WORLDMAP
            c->Cx = atoi(PQgetvalue(result, 0, 18)); // Cx
            c->Cy = atoi(PQgetvalue(result, 0, 19)); // Cy
            c->Ax = c->Cx/S_UNITSIZE;
            c->Ay = c->Cy/S_UNITSIZE;
            c->Bx = c->Ax;
            c->By = c->Ay;

            c->eq[0] = atoi(PQgetvalue(result, 0, 20)); // I_HEAD
            c->eq[1] = atoi(PQgetvalue(result, 0, 21)); // I_L_HAND
            c->eq[2] = atoi(PQgetvalue(result, 0, 22)); // I_R_HAND
            c->eq[3] = atoi(PQgetvalue(result, 0, 23)); // I_BODY
            c->eq[4] = atoi(PQgetvalue(result, 0, 24)); // I_LEG
            c->eq[5] = atoi(PQgetvalue(result, 0, 25)); // I_NECKLACE
            c->eq[6] = atoi(PQgetvalue(result, 0, 26)); // I_RING
            c->coin = atoi(PQgetvalue(result, 0, 27)); // COIN
            PQclear(result);

            memset(query, 0, 256);
            sprintf(query, "SELECT * FROM USERITEM WHERE userid='%s'", userid); //인벤토리
            result = PQexec((PGconn *)conn, query);
            if(PQresultStatus(result) != PGRES_TUPLES_OK) {
                printf("testXX%s\n", PQerrorMessage((PGconn *)conn));
                PQclear(result);
                return 0;
            }
            if(PQntuples(result) == 0) { //아이템이 없는 경우
                printf("pgsql fail return value 0\n");
                PQclear(result);
                return 0;
            }
            c->inven[0] = atoi(PQgetvalue(result, 0, 2)); // 첫 번째 인벤토리 아이템
            c->inven_cnt[0] = atoi(PQgetvalue(result, 0, 3)); // 첫 번째 인벤토리 아이템 개수
            c->inven[1] = atoi(PQgetvalue(result, 0, 4)); // 두 번째 인벤토리 아이템
            c->inven_cnt[1] = atoi(PQgetvalue(result, 0, 5)); // 두 번째 인벤토리 아이템 개수
            c->inven[2] = atoi(PQgetvalue(result, 0, 6)); // 세 번째 인벤토리 아이템
            c->inven_cnt[2] = atoi(PQgetvalue(result, 0, 7)); // 세 번째 인벤토리 아이템 개수
            c->inven[3] = atoi(PQgetvalue(result, 0, 8)); // 네 번째 인벤토리 아이템
            c->inven_cnt[3] = atoi(PQgetvalue(result, 0, 9)); // 네 번째 인벤토리 아이템 개수
            PQclear(result);

            memset(query, 0, 256);
            sprintf(query, "SELECT * FROM SKILL WHERE userid='%s'", userid); //스킬
            result = PQexec((PGconn *)conn, query);
            if(PQresultStatus(result) != PGRES_TUPLES_OK) {
                printf("testXX%s\n", PQerrorMessage((PGconn *)conn));
                PQclear(result);
                return 0;
            }
            if(PQntuples(result) == 0) { //스킬이 없는 경우
                printf("pgsql fail return value 0\n");
                PQclear(result);
                return 0;
            }
            c->skill[0] = atoi(PQgetvalue(result, 0, 2)); // 첫 번째 스킬
            c->skill_lv[0] = atoi(PQgetvalue(result, 0, 3)); // 첫 번째 스킬 레벨
            c->skill[1] = atoi(PQgetvalue(result, 0, 4)); // 두 번째 스킬
            c->skill_lv[1] = atoi(PQgetvalue(result, 0, 5)); // 두 번째 스킬 레벨
            c->skill[2] = atoi(PQgetvalue(result, 0, 6)); // 세 번째 스킬
            c->skill_lv[2] = atoi(PQgetvalue(result, 0, 7)); // 세 번째 스킬 레벨
            c->skill[3] = atoi(PQgetvalue(result, 0, 8)); // 네 번째 스킬
            c->skill_lv[3] = atoi(PQgetvalue(result, 0, 9)); // 네 번째 스킬 레벨
            PQclear(result);

            memset(query, 0, 256);
            sprintf(query, "SELECT * FROM WAREHOUSE WHERE userid='%s'", userid);
            result = PQexec((PGconn *)conn, query);
            if(PQresultStatus(result) != PGRES_TUPLES_OK) {
                printf("testXX%s\n", PQerrorMessage((PGconn *)conn));
                PQclear(result);
                return 0;
            }
            if(PQntuples(result) == 0) { //창고가 없는 경우
                printf("pgsql fail return value 0\n");
                PQclear(result);
                return 0;
            }
            c->ware[0] = atoi(PQgetvalue(result, 0, 1)); // 첫 번째 창고 아이템
            c->ware_cnt[0] = atoi(PQgetvalue(result, 0, 2)); // 첫 번째 창고 아이템 개수
            c->ware[1] = atoi(PQgetvalue(result, 0, 3)); // 두 번째 창고 아이템
            c->ware_cnt[1] = atoi(PQgetvalue(result, 0, 4)); // 두 번째 창고 아이템 개수
            c->ware[2] = atoi(PQgetvalue(result, 0, 5)); // 세 번째 창고 아이템
            c->ware_cnt[2] = atoi(PQgetvalue(result, 0, 6)); // 세 번째 창고 아이템 개수
            c->ware[3] = atoi(PQgetvalue(result, 0, 7)); // 네 번째 창고 아이템
            c->ware_cnt[3] = atoi(PQgetvalue(result, 0, 8)); // 네 번째 창고 아이템 개수
            c->ware[4] = atoi(PQgetvalue(result, 0, 9)); // 다섯 번째 창고 아이템
            c->ware_cnt[4] = atoi(PQgetvalue(result, 0, 10)); // 다섯 번째 창고 아이템 개수
            c->ware[5] = atoi(PQgetvalue(result, 0, 11)); // 여섯 번째 창고 아이템
            c->ware_cnt[5] = atoi(PQgetvalue(result, 0, 12)); // 여섯 번째 창고 아이템 개수
            c->ware[6] = atoi(PQgetvalue(result, 0, 13)); // 일곱 번째 창고 아이템
            c->ware_cnt[6] = atoi(PQgetvalue(result, 0, 14)); // 일곱 번째 창고 아이템 개수
            c->ware[7] = atoi(PQgetvalue(result, 0, 15)); // 여덟 번째 창고 아이템
            c->ware_cnt[7] = atoi(PQgetvalue(result, 0, 16)); // 여덟 번째 창고 아이템 개수
            PQclear(result);

            c->mana_F_cnt = 0; //마나 회복용 카운트
            c->recov_F_cnt = 0; //히어로 회복용 카운트
            c->attack_F_cnt = 0; //히어로 공격 지연용 카운트
            c->regen_F_cnt = 0; //리젠 카운트
            c->dbSaveCnt = 0; //데이터 저장 카운트
            c->move_F_cnt = 0; 

            c->party.flag = 0; //파티 플래그 초기화
            c->party.waitfor = NULL; //기다리는 사람 초기화
            c->party.cnt = 0; //파티 인원 초기화
            c->party.memidx = 0; //자신의 위치
            c->party.infoFcnt = 0; //유저 정보 알림 카운트
            c->party.ison1 = 0; //0: NULL, 1: linked, 2: myself(member#==NULL)
            c->party.ison2 = 0; 
            c->party.ison3 = 0; 
            c->trade.flag = 0; //거래 플래그 초기화
            c->moveLevel = 2;
            c->pkmode = 0; // Pk 모드는 기본적으로 켜 있다.

            c->attack = c->str+c->dex+c->intel+c->level+item_get_attack(c->eq[1])+item_get_attack(c->eq[2]);
            c->hp_m = c->str+c->dex+50;
            c->mana_m = c->intel+50;
            c->defense = item_get_defense(c->eq[0]) + 
                        item_get_defense(c->eq[1]) + 
                        item_get_defense(c->eq[2]) +
                        item_get_defense(c->eq[3]) +
                        item_get_defense(c->eq[4]) +
                        item_get_defense(c->eq[5]) +
                        item_get_defense(c->eq[6]);
            c->dbLoaded = 1;
            return 1;
        }else{
            return 0;
        }
    } else {
        return 0;
    }
}

extern int db_chk_lvup(void * cc,void * con)
{
    type_session *c;
    PGconn *conn;
    // char query[256];
    // PGresult *result;
    
    c=(type_session *)cc;
    conn=(PGconn *)con;
    if(c->level > MAXUSERLEVEL || c->level==0) return 0;
    if(exp_list[c->level]<=c->exp) {
        c->level+=1;
        c->lvpoint+=1;
        // sprintf(query, "UPDATE characters SET LV='%d', PT='%d' WHERE userid='%s'", c->level, c->lvpoint, c->userid);
        // result = PQexec(conn, query);
        // if(PQresultStatus(result) != PGRES_COMMAND_OK) {
        //     printf("update lv & lvpoint error:%s\n", PQerrorMessage(conn));
        //     PQclear(result);
        //     return 0;
        // }
        // PQclear(result);
        return 1;       
    }else return 0;

}

extern type_sockadr * db_ret_udpsock(int idx){
    return NULL;
}
extern int db_ret_udpLen(int idx){
    return 0;
}
extern char * db_ret_tcpip(int idx){
    return NULL;
}
extern short db_ret_tcpport(int idx){
    return -1;
}


extern int db_enque_qry(char * qry){
    PGresult *result;
    int state;

    pthread_mutex_lock(&dbQuelock);

    if(overPos==DBcircQue[putPos].index) {
        pthread_cond_signal(&dbQuecond);
        pthread_mutex_unlock(&dbQuelock);
        result = PQexec(connCHR, qry);
        state = PQresultStatus(result);
        PQclear(result);
        return state;
    }
    memset(DBcircQue[putPos].query, 0, 1024);
    sprintf(DBcircQue[putPos].query, "%s", qry);

    cirQueLen+=1;
    putPos=DBcircQue[putPos].next->index;

    pthread_cond_signal(&dbQuecond);
    pthread_mutex_unlock(&dbQuelock);
    return PGRES_TUPLES_OK;
}

extern short db_item_buy(void *chr, unsigned short invidx){
    int state;
    char query[1024];
    type_session *c;
    PGresult *result;

    c = (type_session *)chr;
    memset(query, 0, 1024);
    sprintf(query, "UPDATE useritem SET IDX_%d=%d, Q_%d=%d WHERE USERID='%s' and NAME='%s'",
        invidx, c->inven[invidx], invidx, c->inven_cnt[invidx], c->userid, c->char_name);
#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(query);
#else
    result = PQexec(connCHR, query);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_item_buy 2ERROR : %s\n", PQerrorMessage(connCHR));
        PQclear(result);
        return 0;
    }

    return 1;
}

extern short db_item_sell(void *chrr, char *data){
    int state;
    char query[1024];
    int tot, invenidx, i, j;
    type_session *c;
    PGresult *result;

    c = (type_session *)chrr;

    memset(query, 0, 1024);
    tot = data[5];
    sprintf(query, "UPDATE useritem SET");
    for(i=0,j=4; i<tot; i++) {
        invenidx = data[j];
        j+=2;
        if(i==0) {
            sprintf(query, "%s IDX_%d=%d, Q_%d=%d",
                query, invenidx, c->inven[invenidx], invenidx, c->inven_cnt[invenidx]
            );
        } else {
            sprintf(query, "%s, IDX_%d=%d, Q_%d=%d",
                query, invenidx, c->inven[invenidx], invenidx, c->inven_cnt[invenidx]
            );
        }
    }
    sprintf(query, "%s WHERE USERID='%s' and NAME='%s'", query, c->userid, c->char_name);

#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(query);
#else
    result = PQexec(connCHR, query);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_item_sell 1ERROR : %s\n", PQerrorMessage(connCHR));
        PQclear(result);
        return 0;
    }

    memset(query, 0, 1024);
    sprintf(query, "UPDATE characters SET coin=%d WHERE USERID='%s' and NAME='%s'",
        c->coin, c->userid, c->char_name);
#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(query);
#else
    result = PQexec(connCHR, query);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_item_sell 2ERROR : %s\n", PQerrorMessage(connCHR));
        PQclear(result);
        return 0;
    }

    return 1;
}

extern short db_item_pick(void *chr, unsigned short invidx){
    int state;
    char query[1024];
    type_session *c;
    PGresult *result;

    c = (type_session *)chr;
    memset(query, 0, 1024);
    
    sprintf(query, "UPDATE useritem SET IDX_%d=%d, Q_%d=%d WHERE USERID='%s' and NAME='%s'",
        invidx, c->inven[invidx], invidx, c->inven_cnt[invidx], c->userid, c->char_name);
    
#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(query);
#else
    result = PQexec(connCHR, query);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_item_pick ERROR : %s\n", PQerrorMessage(connCHR));
        PQclear(result);
        return 0;
    }

    return 1;
}

extern short db_item_wear(void *chr, unsigned char invidx, unsigned char eqidx){
    int state;
    char query[1024];
    type_session *c;
    PGresult *result;

    c = (type_session *)chr;
    memset(query, 0, 1024);

    sprintf(query, "UPDATE useritem SET IDX_%d=%d, Q_%d=%d WHERE USERID='%s' and NAME='%s'",
        invidx, c->inven[invidx], invidx, c->inven_cnt[invidx], c->userid, c->char_name);

#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(query);
#else
    result = PQexec(connCHR, query);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_item_wear ERROR : %s\n", PQerrorMessage(connCHR));
        PQclear(result);
        return 0;
    }
    
    memset(query, 0, 1024);
    switch(eqidx) {
        case 0:
            sprintf(query, "UPDATE characters SET I_HEAD=%d WHERE USERID='%s' and NAME='%s'",
                c->eq[eqidx], c->userid, c->char_name);
            break;
        case 1:
            sprintf(query, "UPDATE characters SET I_L_HAND=%d WHERE USERID='%s' and NAME='%s'",
                c->eq[eqidx], c->userid, c->char_name);
            break;
        case 2:
            sprintf(query, "UPDATE characters SET I_R_HAND=%d WHERE USERID='%s' and NAME='%s'",
                c->eq[eqidx], c->userid, c->char_name);
            break;
        case 3:
            sprintf(query, "UPDATE characters SET I_BODY=%d WHERE USERID='%s' and NAME='%s'",
                c->eq[eqidx], c->userid, c->char_name);
            break;
        case 4:
            sprintf(query, "UPDATE characters SET I_LEG=%d WHERE USERID='%s' and NAME='%s'",
                c->eq[eqidx], c->userid, c->char_name);
            break;
        case 5:
            sprintf(query, "UPDATE characters SET I_NECKLACE=%d WHERE USERID='%s' and NAME='%s'",
                c->eq[eqidx], c->userid, c->char_name);
            break;
        case 6:
            sprintf(query, "UPDATE characters SET I_RING=%d WHERE USERID='%s' and NAME='%s'",
                c->eq[eqidx], c->userid, c->char_name);
            break;
        default:
            return 0;
    }

#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(query);
#else
    result = PQexec(connCHR, query);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_item_wear ERROR : %s\n", PQerrorMessage(connCHR));
        PQclear(result);
        return 0;
    }
    return 1;
    
}

extern short db_item_pos(void *chr, unsigned char sidx, unsigned char didx){
    int state;
    char query[1024];
    type_session *c;
    PGresult *result;

    c = (type_session *)chr;
    memset(query, 0, 1024);

    sprintf(query, "UPDATE useritem set IDX_%d=%d, Q_%d=%d, IDX_%d=%d, Q_%d=%d WHERE USERID='%s' and NAME='%s'",
        sidx, c->inven[sidx], sidx, c->inven_cnt[sidx], didx, c->inven[didx], didx, c->inven_cnt[didx], c->userid, c->char_name);

#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(query);
#else
    result = PQexec(connCHR, query);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_item_pos ERROR : %s\n", PQerrorMessage(connCHR));
        PQclear(result);
        return 0;
    }
    return 1;
}

extern short db_item_trade(void *schr, void *tchr, char *sChange, char *tChange){
    int state;
    char squery[1024], tquery[1024];
    int i, schk=0, tchk=0;
    type_session *s, *tc;
    PGresult *result;

    s = (type_session *)schr;
    tc = (type_session *)tchr;

    memset(squery, 0, 1024);
    memset(tquery, 0, 1024);

    sprintf(squery, "UPDATE userite SET");
    sprintf(tquery, "UPDATE userite SET");

    for(i=0;i<4;i++) {
        if(sChange[i] == 1){
            if(schk == 0) {
                sprintf(squery, "%s IDX_%d=%d, Q_%d=%d", squery, i, s->inven[i], i, s->inven_cnt[i]);
            } else {
                sprintf(squery, "%s, IDX_%d=%d, Q_%d=%d", squery, i, s->inven[i], i, s->inven_cnt[i]);
            }
            schk = 1;
        }
        if(tChange[i] == 1){
            if(tchk == 0) {
                sprintf(tquery, "%s IDX_%d=%d, Q_%d=%d", tquery, i, tc->inven[i], i, tc->inven_cnt[i]);
            } else {
                sprintf(tquery, "%s, IDX_%d=%d, Q_%d=%d", tquery, i, tc->inven[i], i, tc->inven_cnt[i]);
            }
            tchk = 1;
        }
    }

    sprintf(squery, "%s WHERE USERID='%s' and NAME='%s'", squery, s->userid, s->char_name);

#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(squery);
#else
    result = PQexec(connCHR, squery);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_item_trade ERROR : %s\n", PQerrorMessage(connCHR));
        PQclear(result);
        return 0;
    }

    sprintf(tquery, "%s WHERE USERID='%s' and NAME='%s'", tquery, tc->userid, tc->char_name);
#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(tquery);
#else
    result = PQexec(connCHR, tquery);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_item_trade ERROR : %s\n", PQerrorMessage(connCHR));
        PQclear(result);
        return 0;
    }
   
    memset(squery, 0, 1024);
    memset(tquery, 0, 1024);
    sprintf(squery, "UPDATE characters SET coin=%d WHERE USERID='%s' and NAME='%s'", s->coin, s->userid, s->char_name);

#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(squery);
#else
    result = PQexec(connCHR, squery);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_item_trade ERROR : %s\n", PQerrorMessage(connCHR));
        PQclear(result);
        return 0;
    }

    sprintf(tquery, "UPDATE characters SET coin=%d WHERE USERID='%s' and NAME='%s'", tc->coin, tc->userid, tc->char_name);

#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(tquery);
#else
    result = PQexec(connCHR, tquery);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_item_trade ERROR : %s\n", PQerrorMessage(connCHR));
        PQclear(result);
        return 0;
    }
    return 1;

}

extern short db_item_warepos(void *chr, unsigned char invidx, unsigned char wareidx){
    int state;
    char query[1024];
    type_session *c;
    PGresult *result;

    c = (type_session *)chr;
    memset(query, 0, 1024);

    sprintf(query, "UPDATE useritem SET IDX_%d=%d, Q_%d=%d WHERE USERID='%s' and NAME='%s'", 
        invidx, c->inven[invidx], invidx, c->inven_cnt[invidx], c->userid, c->char_name);

#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(query);
#else
    result = PQexec(connCHR, query);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_item_warepos ERROR : %s\n", PQerrorMessage(connCHR));
        PQclear(result);
        return 0;
    }

    memset(query, 0, 1024);
    sprintf(query, "UPDATE warehouse SET IDX_%d=%d, Q_%d=%d WHERE USERID='%s' and NAME='%s'", 
        wareidx, c->ware[wareidx], wareidx, c->ware_cnt[wareidx], c->userid, c->char_name);

#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(query);
#else
    result = PQexec(connCHR, query);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_item_warepos ERROR : %s\n", PQerrorMessage(connCHR));
        PQclear(result);
        return 0;
    }

    return 1;
}

extern short db_levelup(void *chr){
    int state;
    char query[1024];
    type_session *c;
    PGresult *result;

    c = (type_session *)chr;
    memset(query, 0, 1024);

    sprintf(query, "UPDATE characters SET LV=%d,PT=%d WHERE USERID='%s' and HERO_NAME='%s'", 
        c->level, c->lvpoint, c->userid, c->char_name);

#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(query);
#else
    result = PQexec(connCHR, query);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_levelup ERROR : %s\n", PQerrorMessage(connCHR));
        PQclear(result);
        return 0;
    }

    return 1;
}

extern short db_save_exp_money(void *chr){
    int state;
    char query[1024];
    type_session *c;
    PGresult *result;

    c = (type_session *)chr;
    memset(query, 0, 1024);

    sprintf(query, "UPDATE characters SET EXP=%d, COIN=%d WHERE USERID='%s' and HERO_NAME='%s'", 
        c->exp, c->coin, c->userid, c->char_name);

#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(query);
#else
    result = PQexec(connCHR, query);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_save_exp_money ERROR : %s\n", PQerrorMessage(connCHR));
        PQclear(result);
        return 0;
    }

    return 1;
}

extern short db_set_skill(void *chr, unsigned char skidx){
    int state;
    char query[1024];
    type_session *c;
    PGresult *result;

    c = (type_session *)chr;
    memset(query, 0, 1024);

    sprintf(query, "UPDATE skill SET IDX%d=%d, LV%d=%d WHERE USERID='%s' and HERO_NAME='%s'", 
        skidx, c->skill[skidx], skidx, c->skill_lv[skidx], c->userid, c->char_name);

#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(query);
#else
    result = PQexec(connCHR, query);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_set_skill ERROR : %s\n", PQerrorMessage(connCHR));
        PQclear(result);
        return 0;
    }

    return 1;
}

extern short db_save_all(void * chrr,void * conns){
    int state;

    char query[1024];
    type_session *c;
    PGresult *result;
    PGconn* conn = (PGconn*)conns;


    c = (type_session *)chrr;
    if(!c) return 0;
    if(c->dbLoaded==0) return 0;
    memset(query, 0, 1024);

    sprintf(query, "UPDATE characters SET MANA='%d', HP='%d', EXP='%d', SKEXP='%d' CLASSLV='%d', LOC_SVR='%d', LOCX='%d', LOCZ='%d' \
            I_HEAD='%d', I_L_HAND='%d', I_R_HAND='%d', I_BODY='%d', I_LEG='%d' I_NECKLACE='%d', I_RING='%d', COIN='%d' \
            WHERE userid='%s'", 
        c->mana_c, c->hp_c, c->exp, c->skexp, c->classlevel, c->worldmap, c->Cx, c->Cy,
        c->eq[0], c->eq[1], c->eq[2], c->eq[3], c->eq[4], c->eq[5], c->eq[6], c->coin,
        c->userid);

#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(query);
#else
    result = PQexec(conn, query);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_save_all ERROR : %s\n", PQerrorMessage(conn));
        PQclear(result);
        return 0;
    }

    memset(query, 0, 1024);
    sprintf(query, "UPDATE skill SET IDX0=%d, LV0=%d, IDX1=%d, LV1=%d, IDX2=%d, LV2=%d, IDX3=%d, LV3=%d WHERE userid='%s'",
        c->skill[0], c->skill_lv[0], c->skill[1], c->skill_lv[1], c->skill[2], c->skill_lv[2], c->skill[3], c->skill_lv[3], c->userid);

#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(query);
#else
    result = PQexec(conn, query);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_save_all ERROR : %s\n", PQerrorMessage(conn));
        PQclear(result);
        return 0;
    }

    memset(query, 0, 1024);
    sprintf(query, "UPDATE useritem SET IDX_0='%d', Q_0='%d', IDX_1='%d', Q_1='%d', IDX_2='%d', Q_2='%d', IDX_3='%d', Q_3='%d' WHERE userid='%s'",
        c->inven[0], c->inven_cnt[0], c->inven[1], c->inven_cnt[1], c->inven[2], c->inven_cnt[2], c->inven[3], c->inven_cnt[3], c->userid);

#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(query);
#else
    result = PQexec(conn, query);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_save_all ERROR : %s\n", PQerrorMessage(conn));
        PQclear(result);
        return 0;
    }

    memset(query, 0, 1024);
    sprintf(query, "UPDATE TB_HOUSE SET IDX_0=%d, Q_0=%d, IDX_1=%d, Q_1=%d, IDX_2=%d, Q_2=%d, IDX_3=%d, Q_3=%d \
         IDX_4=%d, Q_4=%d, IDX_5=%d, Q_5=%d, IDX_6=%d, Q_6=%d, IDX_7=%d, Q_7=%d WHERE USERID='%s'",
        c->ware[0], c->ware_cnt[0], c->ware[1], c->ware_cnt[1], c->ware[2], c->ware_cnt[2], c->ware[3], c->ware_cnt[3],
        c->ware[4], c->ware_cnt[4], c->ware[5], c->ware_cnt[5], c->ware[6], c->ware_cnt[6], c->ware[7], c->ware_cnt[7], c->userid);

#ifdef _DB_QUERY_ENQUEUE
    state = db_enque_qry(query);
#else
    result = PQexec(conn, query);
    state = PQresultStatus(result);
#endif
    if(state != PGRES_TUPLES_OK) {
        printf("db_save_all ERROR : %s\n", PQerrorMessage(conn));
        PQclear(result);
        return 0;
    }
    printf("db_save_all SUCCESS\n");

    return 1;
}

void* Thread_db(void *arg) {
    int que_len;
    int state, i;
    t_cir_queue *tg;
    PGconn *conn;
    PGresult *result;
    const char *conninfo = "host=localhost port=5432 dbname=mydb user=postgres password=postgres";

    for(i=0;i<CIRQUE_SIZE;i++) {
        if(CIRQUE_SIZE==i+1) {
            DBcircQue[i].next=&DBcircQue[0];
        } else {
            DBcircQue[i].next=&DBcircQue[i+1];
        }
        DBcircQue[i].index=i;
    }

    conn = PQconnectdb(conninfo);
    if (PQstatus(conn) != CONNECTION_OK) {
        fprintf(stderr, "Connection to database failed: %s\n", PQerrorMessage(conn));
        PQfinish(conn);
        return 0;
    }

    for(;;) {
        pthread_mutex_lock(&dbQuelock);
        que_len = cirQueLen;
        while(que_len==0) {
            pthread_cond_wait(&dbQuecond, &dbQuelock);
            que_len = cirQueLen;
        }
        cirQueLen = 0;
        overPos=DBcircQue[getPos].index;
        pthread_mutex_unlock(&dbQuelock);

        i=0;
        tg=&DBcircQue[getPos];
        while(i<que_len){
            i+=1;
            result = PQexec(conn, tg->query);
            state = PQresultStatus(result);
            if(state != PGRES_TUPLES_OK) {
                printf("db_save_all ERROR : %s\n", PQerrorMessage(conn));
                PQclear(result);
            }
            tg = tg->next;
            getPos = tg->index;
            PQclear(result);
        }
        
    }


    return NULL;
}