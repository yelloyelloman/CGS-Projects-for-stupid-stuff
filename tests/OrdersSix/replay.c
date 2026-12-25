// Pipe Phase9A sample headers and six rows through stdin. No game process.
#define main syntheticTests
#include "test.c"
#undef main
int main(void){
    syntheticTests();
    char line[1024];
    int frames=0,units=0,expected=0,complete=0,any[6]={0};
    unsigned start=0,seen=0;
    while(fgets(line,sizeof line,stdin)){
        unsigned now,leader,reg,missingMask;
        if(sscanf(line,"t=%u leader=%u slots=%*s follow=%*s owner=%*s registered=%x missing=%x",
            &now,&leader,&reg,&missingMask)!=4)continue;
        int l=indexOf(leader);assert(l>=0);
        Trail save=trail;setup(l,reg);trail=save;
        for(int j=0;j<6;j++){
            assert(fgets(line,sizeof line,stdin));
            int id,owner,state;
            assert(sscanf(line," id=%d owner=%d state=%d",&id,&owner,&state)==3&&id==(int)ids[j]);
            put(u[j]+0x360,state);
            put(u[j]+0x6c8,owner<0?0:(DWORD)u[indexOf(owner)]);
            Vec pos,v;
            assert(sscanf(strstr(line,"pos="),"pos=%f,%f,%f",&pos.x,&pos.y,&pos.z)==3);
            assert(sscanf(strstr(line,"v298="),"v298=%f,%f,%f",&v.x,&v.y,&v.z)==3);
            memcpy(obj[j]+0x104,&pos,12);memcpy(u[j]+0x298,&v,12);
        }
        if(!missingMask){trail.count=0;start=0;seen=0;continue;}
        if(!start)start=now;
        Team t;assert(team(&t,(DWORD)u[l]));extend(&t,now);
        assert(!(updates&~missingMask));frames++;
        if((seen|updates)!=seen){
            seen|=updates;
            printf("Leader %d after %u ms assigned so far %02X of %02X\n",l,now-start,seen,missingMask);
        }
        if(missingMask==updates)complete++;
        for(int j=0;j<6;j++){
            if(missingMask&(1u<<j))expected++;
            if(updates&(1u<<j)){units++;any[j]++;}
        }
    }
    printf("Replay frames=%d complete=%d assignments=%d/%d Sherman=%d Conners=%d Jones=%d\n",
        frames,complete,units,expected,any[0],any[1],any[2]);
    assert(frames&&any[0]&&any[1]&&any[2]);
    return 0;
}
