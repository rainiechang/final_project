#include "store.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    /*輸入*/
    char line[256];

    /*輸入裡的指令*/
    char cmd[32];

    while(fgets(line,sizeof(line),stdin)!=NULL){
        
        /*有東西繼續讀沒東西跳過*/
        if(sscanf(line,"%31s",cmd)!=1){continue;}

        if(strcmp(cmd,"QUIT")==0){  /*QUIT*/
            store_free_all();
            printf("BYE\n");
            return 0;
        }else if (strcmp(cmd,"PRICE")==0) {   /*PRICE*/         
            char pid[16];                              
            int price;                                
            sscanf(line, "%*s %15s %d", pid, &price);
            store_price(pid, price); 
        }else if (strcmp(cmd,"IMPORT")==0){
            char filename[256];
            sscanf(line,"%*s %255s",filename);
            store_import(filename);
        }else if(strcmp(cmd,"QUERY")==0){
            char pid[16];
            sscanf(line,"%*s %15s",pid);
            store_query(pid);
        }else if (strcmp(cmd,"REPORT")==0){
            store_report();
        }else if (strcmp(cmd,"CART")==0){
            char cid[16];
            sscanf(line,"%*s %15s",cid);
            store_cart(cid);
        }else if(strcmp(cmd,"ADD")==0){
            char cid[16];
            char pid[16];
            int qty;
            sscanf(line,"%*s %15s %15s %d",cid,pid,&qty);
            store_add(cid,pid,qty);
        }else if(strcmp(cmd,"CHECKOUT")==0){
            char cid[16];
            sscanf(line,"%*s %15s",cid);
            store_checkout(cid);
        }else if(strcmp(cmd,"PROMO")==0){
            char a[16];
            char b[16];
            int p,n;
            sscanf(line,"%*s %15s %d %15s %d",a,&n,b,&p);
            store_promo(a,n,b,p);
        }else if(strcmp(cmd,"SAVE")==0){
            char filename[256];
            sscanf(line,"%*s %255s",filename);
            store_save(filename);
        }else if(strcmp(cmd,"LOAD")==0){
            char filename[256];
            sscanf(line,"%*s %255s",filename);
            store_load(filename);
        }
        
    }

    store_free_all();
    return 0;
}