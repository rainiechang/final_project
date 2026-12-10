#ifndef STORE_H
#define STORE_H

/*批次資訊*/
typedef struct Batch
{
    int id,qty,cost;
    struct Batch *next;     /*同商品的下一個批次*/
}Batch;

/*商品資訊*/
typedef struct Product
{
    char id[16];
    char name[32];
    int price;
    Batch *head;       /*最舊的批次*/
    Batch *tail;       /*最新的批次*/
    struct Product *next;       /*下一個商品(按編號排序)*/
}Product;

/*IMPORT：讀進貨檔*/
void store_import(const char *filename);

/*CART：建立空的購物車*/
void store_cart(const char *cid);

/*ADD：把商品放到購物車*/
void store_add(const char *cid,const char *pid,int qty);

/*CHECKOUT：結帳*/
void store_checkout(const char *cid);

/*PRICE：設定商品售價 */
void store_price(const char *pid, int price);   

/*QUERY：詢問商品狀況*/
void store_query(const char *pid);

/*REPORT：商店庫存損益*/
void store_report(void);

/*PROMO：設定促銷*/
void store_promo(const char *a,int n,const char *b,int p);

/*SAVE：把所有資料寫進檔案*/
void store_save(const char *filename);

/*LOAD：從檔案讀資料*/
void store_load(const char *filename);

/*釋放記憶體*/
void store_free_all(void);  

#endif