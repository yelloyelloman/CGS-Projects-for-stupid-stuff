// The render thread owns the pointers. Only a value snapshot reaches the logger.
typedef struct {
    DWORD id, state;
    BYTE role, flags;
    float life, initial;
} Soldier;
typedef struct {
    Soldier unit[6];
    int shown[5], leader, missing;
    unsigned linked, slots, seen;
    int reason;
    BOOL early;
} Roster;
static Roster view;
static const DWORD ids[]={0,1,2,3,364,365};
static int indexOf(DWORD id){
    for(int i=0;i<6;i++)if(ids[i]==id)return i;
    return -1;
}
static DWORD word(const BYTE *p){DWORD v;memcpy(&v,p,4);return v;}
static BOOL field(DWORD p,DWORD offset,void *out,DWORD len){
    return p>=65536 && p<0xfff00000 && readmem((void*)(p+offset),out,len);
}
#ifndef MOCK
static DWORD listHead(void){
    BYTE side, dim[2];
    DWORD manager,table,head;
    // Squad refresh requests category 1 for the local side.
    if(!readmem((void*)0x71849c,&side,1)||side>=128||
       !readmem((void*)0x8de7c0,&manager,4)||!field(manager,0x10,dim,2)||
       side>=dim[0]||dim[1]<=1||!field(manager,4,&table,4)||
       !field(table,4*(side*dim[1]+1),&head,4))return 0;
    return head;
}
static BOOL earlyRoster(void){
    DWORD campaign;
    int level;
    return readmem((void*)0x727c1c,&campaign,4)&&field(campaign,4,&level,4)&&level<5;
}
#else
static DWORD mockHead;
static DWORD listHead(void){return mockHead;}
static BOOL earlyRoster(void){return FALSE;}
#endif
// Validate all six IDs and match the five actual widget pointers before drawing.
// Bounds also limit work if the chain is corrupt or belongs to another mission.
static int inspectRoster(const BYTE *data,Roster *r){
    DWORD leader,owners[4],units[6]={0},shown[5];
    BYTE side;
    *r=(Roster){.missing=-1,.leader=-1};
    if(!field(word(data+0xd8),0x448,&leader,4)||!field(leader,0x15,&side,1)||
       !field(leader,0x6e8,owners,sizeof owners))return 1;
    memcpy(shown,data+0xdc,sizeof shown);
    DWORD p=listHead();
    // A visible unit can also start the scan if it heads the complete chain.
    if(!p)p=shown[0];
    for(int n=0;p && n<64;n++){
        BYTE header[0x28];
        if(!field(p,0,header,sizeof header))return 2;
        int i=indexOf(word(header+8));
        if(i>=0 && header[0x15]==side){
            if(units[i])return 3;
            units[i]=p;
            r->seen|=1u<<i;
            if(p==leader)r->leader=i;
        }
        p=word(header+0x18);
    }
    if(p||r->seen!=63||r->leader<0)return 4;
    unsigned visible=0;
    for(int j=0;j<5;j++){
        int i=0;
        while(i<6 && units[i]!=shown[j])i++;
        if(i==6 || (visible&(1u<<i)))return 5;
        visible|=1u<<i;
        r->shown[j]=i;
    }
    for(int i=0;i<6;i++){
        if(!(visible&(1u<<i)))r->missing=i;
        Soldier *s=&r->unit[i];
        DWORD u=units[i],owner;
        BYTE fields[0x6cc];
        if(!field(u,0,fields,sizeof fields)||word(fields+8)!=ids[i]||fields[0x15]!=side||
           !field(word(fields+0x24),0x243,&s->role,1)||!field(u,0xd7c,&s->flags,1))return 6;
        s->id=ids[i];s->state=word(fields+0x360);owner=word(fields+0x6c8);
        memcpy(&s->life,fields+0x13c,4);memcpy(&s->initial,fields+0x144,4);
        if(owner==leader)r->linked|=1u<<i;
        for(int j=0;j<4;j++)if(owners[j]==u)r->slots|=1u<<i;
    }
    r->early=earlyRoster();
    Soldier *m=&r->unit[r->missing];
    if(m->role>3||!isfinite(m->life)||!isfinite(m->initial)||m->initial<=0)return 7;
    return 0;
}
static float fraction(const Soldier *s){
    return fminf(1,fmaxf(0,s->life/s->initial));
}
#ifndef MOCK
static SRWLOCK gate=SRWLOCK_INIT;
static Roster sample;
static BOOL fresh;
static void publish(void){
    if(TryAcquireSRWLockExclusive(&gate)){
        sample=view;fresh=TRUE;
        ReleaseSRWLockExclusive(&gate);
    }
}
static int summaryLine(char *line,size_t size){
    AcquireSRWLockExclusive(&gate);
    BOOL ready=fresh;
    Roster r=sample;fresh=FALSE;
    ReleaseSRWLockExclusive(&gate);
    if(!ready)return 0;
    if(r.reason)return snprintf(line,size,"roster skip=%d seen=%02X\r\n",r.reason,r.seen);
    Soldier *s=r.unit;
    return snprintf(line,size,
        "native=%lu,%lu,%lu,%lu,%lu leader=%lu extra=%lu role=%u hp=%.1f/%.1f "
        "ids=0,1,2,3,364,365 flags=%02X,%02X,%02X,%02X,%02X,%02X "
        "states=%lu,%lu,%lu,%lu,%lu,%lu ownerMask=%02X slotMask=%02X\r\n",
        ids[r.shown[0]],ids[r.shown[1]],ids[r.shown[2]],ids[r.shown[3]],ids[r.shown[4]],
        ids[r.leader],ids[r.missing],s[r.missing].role,s[r.missing].life,s[r.missing].initial,
        s[0].flags,s[1].flags,s[2].flags,s[3].flags,s[4].flags,s[5].flags,
        s[0].state,s[1].state,s[2].state,s[3].state,s[4].state,s[5].state,r.linked,r.slots);
}
#endif
