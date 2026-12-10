#include "store.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*整間店的資料*/
static Product *g_products=NULL;    /*商品串的開頭(沒東西)*/
static int g_next_batch=1;  /*下一個要發出去的批號*/
static int g_revenue=0; /*累積營收*/
static int g_costog=0;  /*累積銷貨成本*/
static int g_giftcost=0; /*累積禮贈品成本*/
/*促銷：買A至少N個，B就打P折*/
static int g_has_promo=0;
static char g_promo_a[16];
static int g_promo_n=0;
static char g_promo_b[16];
static int g_promo_p=0;

/*購物車*/
#define MAX_CARTS 10
#define MAX_ITEMS 100

/*購物車裡的一項*/
typedef struct 
{
    char pid[16];
    int qty;
}CartItem;

/*一台購物車*/
typedef struct 
{
    char id[16];
    int open;       /*購物車是否開啟*/
    int n_items;
    CartItem items[MAX_ITEMS];  /*MAX_ITEMS=100*/
}Cart;

/*十台購物車位置*/
static Cart g_carts[MAX_CARTS];     /*MAX_CARTS=10*/

/*找一台開著的購物車*/
static Cart *find_cart(const char *cid)
{
    for(int i=0;i<MAX_CARTS;i++){
        if(g_carts[i].open&&strcmp(g_carts[i].id,cid)==0){
            return &g_carts[i];
        }
    }
    return NULL;
}

/*用商品編號找商品*/
static Product *find_product(const char*id)
{
    Product *p=g_products;
    while (p!=NULL)
    {
        if(strcmp(p->id,id)==0){
            return p;
        }
        p=p->next;
    }
    return NULL;
}

/*新增一個商品*/
static Product *add_product(const char *id,const char *name)
{
    /*要一個product大小的記憶體*/
    Product *p=malloc(sizeof(Product));
     /*沒借到就結束*/
    if(p==NULL){
        exit(1);
    }
    strcpy(p->id,id);
    strcpy(p->name,name);
    p->head=NULL;
    p->next=NULL;
    p->price=-1;
    p->tail=NULL;
    /*把p照順序放進商品列*/
    if(g_products==NULL||strcmp(id,g_products->id)<0){  /*沒東西或p編號最小 p要放在第一個*/
        p->next=g_products;
        g_products=p;
    }else{  /*p沒有要放在第一個*/
        Product *prev=g_products;
        while (prev->next!=NULL&&strcmp(prev->next->id,id)<0){
            prev=prev->next;
        }
        p->next=prev->next;
        prev->next=p;
    }
    return p;
}

/*幫商品新增一個批次*/
static void add_batch(Product *p,int qty,int cost)
{
    /*要一個batch大小的記憶體*/
    Batch *b=malloc(sizeof(Batch));
    if(b==NULL){
        exit(1);
    }
    b->id=g_next_batch;
    g_next_batch++;
    b->cost=cost;
    b->qty=qty;
    b->next=NULL;

    /*把b放到他的商品列裡*/
    if(p->tail==NULL){  /*都沒東西*/
        p->head=b;
    }else{              /*已經有東西*/
        p->tail->next=b;
    }
    p->tail=b;
}

/*處理進貨檔的一句話*/
static void import_line(char *line)
{
    char *a=strstr(line,"###");
    char *b=strstr(line,"@@@");
    char *c=strstr(line,"&&&");
    *a='\0';
    *b='\0';
    char *id=line;
    char *name=a+3;
    int qty=atoi(b+3);
    int cost=atoi(c+3);
    Product *p=find_product(id);
    if(p==NULL){
        p=add_product(id,name);
    }
    add_batch(p,qty,cost);
}

/*IMPORT：讀進貨檔*/
void store_import(const char *filename)
{
    /*打開檔案*/
    FILE *fp=fopen(filename,"r");
    if(fp==NULL){   /*找不到檔案*/
        printf("ERR FILE_OPEN\n");
        return;
    }
    char line[256];
    int count=0;   /*這次有幾個批次*/ 
    while (fgets(line,sizeof(line),fp))
    {
        if(strstr(line,"###")==NULL){
            continue;
        }
        import_line(line);
        count++;
    }
    fclose(fp);
    printf("OK IMPORT %d\n",count);
}

/*CART：建立空的購物車*/
void store_cart(const char *cid)
{
    for(int i=0;i<MAX_CARTS;i++){
        if(g_carts[i].open==0){
            strcpy(g_carts[i].id,cid);
            g_carts[i].open=1;
            g_carts[i].n_items=0;
            printf("OK CART %s\n",cid);
            return;
        }
    }
}

/*ADD：把商品放到購物車*/
void store_add(const char *cid,const char *pid,int qty)
{
    Cart *c=find_cart(cid);
    if(c==NULL){
        printf("ERR NO_CART\n");
        return;
    }
    if(find_product(pid)==NULL){
        printf("ERR NO_PRODUCT\n"); 
        return;
    }
    /*車子裡有一樣的商品*/
    for(int i=0;i<c->n_items;i++){
        if(strcmp(c->items[i].pid,pid)==0){
            c->items[i].qty+=qty;
            printf("OK ADD %s %s %d\n",cid,pid,c->items[i].qty);
            return;
        }
    }
    /*車子裡沒有這個商品*/
    strcpy(c->items[c->n_items].pid,pid);
    c->items[c->n_items].qty=qty;
    c->n_items++;
    printf("OK ADD %s %s %d\n",cid,pid,qty);
}

/*算一個商品的所有批次的qty總和*/
static int stock_of(Product *p)
{
    int stock=0;
    Batch *b=p->head;
    while (b!=NULL)
    {
        stock+=b->qty;
        b=b->next;
    }
    return stock;
}

/*查購物車c裡，某個商品p要買幾個*/
static int cart_qty(Cart *c,const char *pid)
{
    for (int i=0;i<c->n_items; i++)
    {
        if(strcmp(c->items[i].pid,pid)==0){
            return c->items[i].qty;
        }
    }
    return 0;
}

/*從商品P拿qty個*/
static int take_fifo(Product *p,int qty)
{
    int cost=0;
    while (qty>0)
    {
        Batch *b=p->head;
        int take;
        if(b->qty<qty){
            take=b->qty;
        }else{
            take=qty;
        }
        b->qty-=take;
        qty-=take;
        cost+=b->cost*take;
        if(b->qty==0){  /*那一批都被拿完了*/
            p->head=b->next;
            if(p->head==NULL){  /*刪掉的是最後一批*/
                p->tail=NULL;
            }   
            free(b);
        }
    }
    return cost;
}

/*CHECKOUT：結帳*/
void store_checkout(const char *cid)
{
    /*找購物車，找到就關閉*/
    Cart *c=find_cart(cid);
    if(c==NULL){
        printf("ERR NO_CART\n");
        return;
    }
    c->open=0;

    /*照商品編號查售價、庫存*/
    Product *p=g_products;
    while (p!=NULL)
    {
        int q=cart_qty(c,p->id);
        if(q>0){
            if(p->price==-1){
                printf("ERR NO_PRICE\n");
                return;
            }
            if(stock_of(p)<q){
                printf("ERR INSUFFICIENT %s\n", p->id);
                return;
            }
        }
        p=p->next;
    }
    
    /*算錢、印收據*/
    printf("RECEIPT %s\n",cid);
    int total=0;
    p=g_products;
    while (p!=NULL)
    {
        int q=cart_qty(c,p->id);
        if(q>0){
            int percent=100;    /*折扣百分比*/

            /*有折扣、商品是B、A有買N個，打折*/
            if(g_has_promo&&strcmp(p->id,g_promo_b)==0&&cart_qty(c,g_promo_a)>=g_promo_n){
                percent=g_promo_p;
            }
            int subtotal=(p->price*q*percent+50)/100;
            total+=subtotal;
            if (percent == 100) {
                printf("  %s x%d @%d = %d\n",p->id,q,p->price,subtotal);
            } else {
                printf("  %s x%d @%d *%d%% = %d\n",p->id,q,p->price,percent,subtotal);
            }
        }
        p=p->next;
    }

    /*扣庫存、算成本*/
    int cost=0;
    p=g_products;
    while (p!=NULL)
    {
        int q=cart_qty(c,p->id);
        if(q>0){
            cost+=take_fifo(p,q);
        }
        p=p->next;
    }
    printf("TOTAL %d\n",total);
    printf("COST %d\n",cost);
    
    /*贈品：滿1000送1個*/
    int want=total/1000;
    int given=0;
    int giftcost=0;
    while (given<want)
    {
        Product *best=NULL;     /*目前最適合送的商品*/
        int best_diff=0;    /*售價-最舊批次成本*/
        p=g_products;
        while (p!=NULL)
        {
            if(p->price!=-1&&p->head!=NULL){
                int diff=p->price-p->head->cost;
                if(best==NULL||diff<best_diff){
                    best=p;
                    best_diff=diff;
                }
            }
            p=p->next;
        }
        if(best==NULL){     /*沒有商品可以送*/
            break;
        }
        int gift_cost=take_fifo(best,1);
        giftcost+=gift_cost;
        given++;
        printf("GIFT %s @%d\n",best->id,gift_cost);
    }
    if(given==0){   /*都沒送*/
        printf("GIFT none\n");
    }
    if(given<want){     /*少送*/
        printf("GIFT_SHORT %d\n",want-given);
    }
    

    /*利潤*/
    printf("PROFIT %d\n",total-cost-giftcost);
    g_revenue+=total;
    g_costog+=cost;
    g_giftcost+=giftcost;
}

/*PRICE：設定商品售價*/
void store_price(const char *pid, int price)
{
    Product *p = find_product(pid);   
    if (p == NULL) {                 
        printf("ERR NO_PRODUCT\n");   
        return;                       
    }
    p->price = price;                 
    printf("OK PRICE %s %d\n", pid, price); 
}

/*QUERY：查詢一個商品*/
void store_query(const char *pid)
{
    Product *p=find_product(pid);
    if(p==NULL){
        printf("ERR NO_PRODUCT\n");
        return;
    }
    int stock=0;
    Batch *b=p->head;
    while (b!=NULL)
    {
        stock+=b->qty;
        b=b->next;
    }
    if(p->price==-1){   /*如果還沒設定售價*/
        printf("QUERY %s %s price=none stock=%d\n",p->id,p->name,stock);
    }else{
        printf("QUERY %s %s price=%d stock=%d\n",p->id,p->name,p->price,stock);
    }
    b=p->head;
    while (b!=NULL)
    {
        printf("  #%d qty=%d cost=%d\n",b->id,b->qty,b->cost);
        b=b->next;
    }
}

/*REPORT：商品庫存損益*/
void store_report(void)
{
    printf("REPORT\n");
    Product *p=g_products;
    while (p!=NULL)
    {
        int stock=0,value=0;
        Batch *b=p->head;
        while (b!=NULL)
        {
            stock+=b->qty;
            value+=b->qty*b->cost;
            b=b->next;
        }
        if(stock>0){
            printf("  %s stock=%d value=%d\n",p->id,stock,value);
        }
        p=p->next;
    }
    printf("REVENUE %d\n",g_revenue);
    printf("COGS %d\n",g_costog);
    printf("GIFTCOST %d\n",g_giftcost);
    printf("PROFIT %d\n",g_revenue-g_costog-g_giftcost);
}
 
/*PROMO：設定促銷*/
void store_promo(const char *a,int n,const char *b,int p)
{
    strcpy(g_promo_a,a);
    strcpy(g_promo_b,b);
    g_promo_n=n;
    g_promo_p=p;
    g_has_promo=1;
    printf("OK PROMO\n");
}

/*釋放商品跟批次的記憶體*/
static void free_products(void)
{
    Product *p=g_products;
    while (p!=NULL)
    {
        Batch *b=p->head;
        while (b!=NULL)
        {
            Batch *next_b=b->next;
            free(b);
            b=next_b;
        }
        Product *next_p=p->next;
        free(p);
        p=next_p;
    }
    g_products=NULL;
}

/*SAVE：把所有資料寫進檔案*/
void store_save(const char *filename)
{
    FILE *fp=fopen(filename,"w");
    if(fp==NULL){
        printf("ERR FILE_OPEN\n");
        return;
    }

    /*數商品數、批號數*/
    int n_products=0;
    int n_batches=0;
    Product *p=g_products;
    while (p!=NULL)
    {
        n_products++;
        Batch *b=p->head;
        while (b!=NULL)
        {
            n_batches++;
            b=b->next;
        }
        p=p->next;
    }

    /*寫下一個批號*/
    fprintf(fp,"NEXT_BATCH %d\n",g_next_batch);

    /*寫商品*/
    fprintf(fp,"PRODUCTS %d\n",n_products);
    p=g_products;
    while (p!=NULL)
    {
        fprintf(fp,"%s %d\n",p->id,p->price);
        fprintf(fp,"%s\n",p->name);
        p=p->next;
    }

    /*寫促銷*/
    fprintf(fp,"PROMO %d\n",g_has_promo);
    if(g_has_promo){
        fprintf(fp,"%s %d %s %d\n",g_promo_a,g_promo_n,g_promo_b,g_promo_p);
    }

    /*寫累計*/
    fprintf(fp,"TOTALS %d %d %d\n",g_revenue,g_costog,g_giftcost);

    /*寫批次*/
    fprintf(fp,"BATCHES %d\n",n_batches);
    p=g_products;
    while (p!=NULL)
    {
        Batch *b=p->head;
        while (b!=NULL)
        {
            fprintf(fp,"%s %d %d %d\n",p->id,b->id,b->qty,b->cost);
            b=b->next;
        }
        p=p->next;
    }
    fclose(fp);
    printf("OK SAVE\n");
}

/*把字串結尾的\n去掉*/
static void remove_newline(char *s)
{
    s[strcspn(s,"\r\n")]='\0';
}

/*LOAD：從檔案讀資料*/
void store_load(const char *filename)
{
    FILE *fp=fopen(filename,"r");
    if(fp==NULL){
        printf("ERR FILE_OPEN\n");
        return;
    }
    free_products();
    char line[256];
    int n;      /*有幾筆的數量(商品數、批次數)*/
    int saved_next;     /*檔案紀錄的下一筆批號*/

    /*NEXT_BATCH*/
    fgets(line,sizeof(line),fp);
    sscanf(line,"%*s %d",&saved_next);

    /*PRODUCTS*/
    fgets(line,sizeof(line),fp);
    sscanf(line,"%*s %d",&n);
    for(int i=0;i<n;i++){
        char id[16];
        int price;
        fgets(line,sizeof(line),fp);
        sscanf(line,"%15s %d",id,&price);
        char name[256];
        fgets(name,sizeof(name),fp);
        remove_newline(name);
        Product *p=add_product(id,name);
        p->price=price;
    }

    /*PROMO*/
    fgets(line,sizeof(line),fp);
    sscanf(line,"%*s %d",&g_has_promo);
    if(g_has_promo){
        fgets(line,sizeof(line),fp);
        sscanf(line,"%15s %d %15s %d",g_promo_a,&g_promo_n,g_promo_b,&g_promo_p);
    }

    /*TOTAL*/
    fgets(line,sizeof(line),fp);
    sscanf(line,"%*s %d %d %d",&g_revenue,&g_costog,&g_giftcost);

    /*BATCHES*/
    fgets(line,sizeof(line),fp);
    sscanf(line,"%*s %d",&n);   /*批次數量*/
    for(int i=0;i<n;i++){
        char id[16];
        int bid,qty,cost;
        fgets(line,sizeof(line),fp);
        sscanf(line,"%15s %d %d %d",id,&bid,&qty,&cost);
        g_next_batch=bid;   /*讓add_batch用這個批號*/
        add_batch(find_product(id),qty,cost);   /*找商品，把批次接在尾*/
    }
    g_next_batch=saved_next;    /*設NEXT_BATCH讀到的值*/

    fclose(fp);

    /*所有購物車關閉*/
    for(int i=0;i<MAX_CARTS;i++){
        g_carts[i].open=0;
    }

    printf("OK LOAD\n");
}

/*釋放記憶體*/
void store_free_all(void)
{
    free_products();    /*QUIT時釋放*/
}
