// Only called on the game window thread. Pointers never survive an event.
typedef struct {
    DWORD address, owner, vehicle, objFlags, state;
    float hp;
    BYTE flags, role, side, excluded;
} Member;
typedef struct {
    DWORD player, context, widget;
    int order[5];
    Member members[6];
    int leader, extra;
    BYTE selected;
} Snapshot;
static const DWORD ids[6]={0,1,2,3,364,365};
static int indexOf(DWORD id){
    for(int i=0;i<6;i++)if(ids[i]==id)return i;
    return -1;
}
typedef struct { DWORD manager,ui,count,mode; BYTE side; } Globals;
static BOOL readAt(DWORD p,DWORD offset,void *dst,DWORD n){
    SIZE_T got;
    return p>=0x10000 && p<0xfff00000 &&
        ReadProcessMemory(GetCurrentProcess(),(void*)(p+offset),dst,n,&got) && got==n;
}
#define GET(p,off,v) readAt((p),(off),&(v),sizeof(v))
static DWORD word(const BYTE *p){DWORD n;memcpy(&n,p,4);return n;}

static const char *snapshot(const Globals *g,Snapshot *s){
    *s=(Snapshot){.leader=-1,.extra=-1};
    if(g->mode || g->count!=1 || g->side!=0)return "single-player context";
    BYTE ui[0x8c],w[0xf8],player[0x488];
    if(!GET(g->ui,0,ui)||word(ui)!=0x6ccc68)return "HUD owner";
    DWORD widget=s->widget=word(ui+0x88);
    if(!GET(widget,0,w)||word(w)!=0x6cc998||word(w+0x18)!=0x27edfb96||
       (word(w+0x20)&0x108000)!=0x108000||w[0x81]!=5||w[0x3c]!=2)return "five active HUD slots required";
    s->selected=w[0x7e];
    s->player=word(w+0xd8);
    if(s->player!=word(ui+0x7c)||!GET(s->player,0,player)||word(player)!=0x6c3fa4)
        return "player identity";
    s->context=word(player+0x484);
    if(s->context!=word(w+0xd4)||s->context!=word(ui+0x78))return "player context";
    BYTE dim[2];
    DWORD table,p;
    if(!GET(g->manager,0x10,dim)||!dim[0]||dim[1]<2||
       !GET(g->manager,4,table)||!GET(table,4,p))return "side-zero list";
    int n=0;
    for(;p && n<64;n++){
        BYTE h[0x34];
        if(!GET(p,0,h))return "bad list";
        int i=indexOf(word(h+8));
        if(i>=0){
            Member *m=&s->members[i];
            if(m->address||word(h)!=0x6ca098 || h[0x15]!=g->side)return "duplicate or invalid soldier";
            m->address=p;
            m->side=h[0x15];
            static const BYTE roles[]={3,2,1,0,0,0};
            if(!GET(word(h+0x24),0x243,m->role)||m->role!=roles[i]||
               !GET(word(h+0x30),0x10,m->objFlags)||!GET(p,0x13c,m->hp)||
               !GET(p,0x360,m->state)||!GET(p,0x3a0,m->owner)||!GET(p,0x788,m->vehicle)||
               !GET(p,0xd7c,m->flags)||!GET(p,0xf9a,m->excluded))return "unit fields or role";
            if(p==word(player+0x448))s->leader=i;
        }
        p=word(h+0x18);
    }
    if(p||s->leader<0||s->members[s->leader].owner!=s->player)return "leader or list";
    unsigned visible=0;
    for(int j=0;j<5;j++){
        DWORD shown=word(w+0xdc+4*j);
        int i=0;
        while(i<6 && shown!=s->members[i].address)i++;
        if(!shown||i==6||(visible&(1u<<i)))return "slot mismatch";
        s->order[j]=i;
        visible|=1u<<i;
    }
    for(int i=0;i<6;i++){
        if(!s->members[i].address)return "incomplete roster";
        if(!(visible&(1u<<i)))s->extra=i;
    }
    return NULL;
}

typedef int (TC *Predicate)(DWORD);
typedef DWORD (TC *Request)(DWORD,DWORD);
typedef struct {Predicate down,side; Request request;} Native;
typedef struct {int previous,requested;} Toggle;
static const char *choose(const Snapshot *s,const Toggle *t,int *out){
    int i=(t->requested==s->leader)?t->previous:s->extra;
    if(i<0||i>=6||i==s->leader)return "no distinct target";
    *out=i;
    const Member *from=s->members+s->leader, *to=s->members+i;
    if(to->owner)return "already owned";
    if(!(to->flags&2)||!(from->flags&2))return "control disabled";
    if(!(isfinite(to->hp)&&to->hp>0&&isfinite(from->hp)&&from->hp>0))return "no health";
    if((to->objFlags|from->objFlags)&0x20000)return "inactive entity";
    if((to->excluded|from->excluded)&4)return "special unit";
    if(to->vehicle||from->vehicle)return "vehicle";
    return NULL;
}
typedef struct {DWORD result;BOOL called,paired;} Outcome;
static const char *attempt(const Snapshot *s,int i,Toggle *t,const Native *api,Outcome *o){
    DWORD unit=s->members[i].address,old=s->members[s->leader].address;
    if((DWORD)api->side(unit)!=s->context||(DWORD)api->side(old)!=s->context)return "other team";
    if(api->down(unit)||api->down(old))return "downed";
    DWORD current,owner;
    BYTE flags;
    if(!GET(s->player,0x448,current)||current!=old||!GET(unit,0x3a0,owner)||owner||
       !GET(unit,0xd7c,flags)||!(flags&2))return "changed before call";
    o->called=TRUE;
    o->result=api->request(s->player,unit);
    o->paired=GET(s->player,0x448,current)&&current==unit&&GET(unit,0x3a0,owner)&&owner==s->player;
    if(o->paired){
        if(t->requested==s->leader)*t=(Toggle){-1,-1};
        else *t=(Toggle){s->leader,i};
    }
    return NULL;
}
typedef struct {BOOL armed,down,used;DWORD last;} Key;
static BOOL edge(Key *key,BOOL foreground,BOOL ctrl,BOOL f7,DWORD now){
    if(!foreground){key->armed=key->down=FALSE;return FALSE;}
    if(!f7){key->armed=TRUE;key->down=FALSE;return FALSE;}
    if(key->down)return FALSE;
    key->down=TRUE;
    if(!ctrl||!key->armed||(key->used && now-key->last<750))return FALSE;
    key->used=TRUE;key->last=now;
    return TRUE;
}


// Only insert the missing soldier between the last and first eligible rows.
// The event arrives after the native widget has moved its selection.
enum { PASS, ENTER, EXIT_EXTRA };
static int route(const Snapshot *s,DWORD ev,unsigned eligible,int *row){
    if((ev!=0x17 && ev!=0x18)||s->selected>=5||!eligible)return PASS;
    int step=ev==0x17?1:-1;
    int first=step>0?0:4,last=4-first;
    while(first>=0&&first<5&&!(eligible&(1u<<first)))first+=step;
    if(first<0||first>4)return PASS;
    while(!(eligible&(1u<<last)))last-=step;
    *row=first;
    if(s->leader==s->extra)return EXIT_EXTRA;
    return s->selected==first && s->leader==s->order[last] && first!=last ? ENTER:PASS;
}
