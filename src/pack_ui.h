/* The menu and in-match overlay share the same reticle geometry. */
static void glassMark(int x,int y,int g,bool full){
    int r=full?15:10;
    Color hot=0xff7949;
    if(g==2){
        for(int i=0;i<48;i++){
            if(i%12<2)continue;
            float a=i*TAU/48;
            int u=x+(int)roundf(cosf(a)*r),v=y+(int)roundf(sinf(a)*r);
            box(u-1,v-1,3,3,INK,60);box(u,v,2,2,0xffbb60,202);
        }
    }
    if(g==3){
        int l=full?43:25;
        for(int s=-1;s<2;s+=2){
            int a=s<0?-l:5;
            box(x+a,y-1,l-4,3,WHITE,90);box(x-1,y+a,3,l-4,WHITE,90);
            box(x+a,y,l-4,1,INK,250);box(x,y+a,1,l-4,INK,250);
            for(int j=1;j<=3;j++){
                int k=s*j*(full?10:6);
                box(x+k,y-2,1,5,INK,220);box(x-2,y+k,5,1,INK,220);
            }
        }
        hot=0xffbb78;
    }
    if(g==1){
        box(x-5,y-5,11,11,hot,20);box(x-3,y-3,7,7,hot,40);
    }
    box(x-2,y-2,5,5,INK,172);box(x-1,y-1,3,3,g?hot:WHITE,256);
    pix(x,y,0xfff8df);
}
static void packMenu(void){
    const bool edit=state==EDIT_PACK;
    const Loadout *q=edit?&draft:&packs[packChoice];
    const char *names[]={"PRIMARY","BACKUP","OPTIC","OPERATOR","PERK","FINISH"};
    const char *values[]={gear[q->first].name,gear[q->second].name,optics[q->optic],classes[q->operatorId],perks[q->perk],finishes[q->skin]};
    char title[42],label[80];
    if(edit)snprintf(title,sizeof title,"EDIT  /  %s",q->name);else strcpy(title,"LOADOUTS");
    heading(title,packOrigin==PAUSE?"NEXT RESPAWN":"CREATE A CLASS");
    for(int k=0;k<(edit?6:5);k++){
        int y=66+(edit?30:36)*k;
        bool active=(edit?packRow:packChoice)==k;
        box(21,y,185,edit?29:34,INK,188);
        if(active)highlight(21,y,185,edit?29:34);
        Color ink=active?GOLD:WHITE;
        if(edit){
            text(0,30,y+21,active?GOLD:MUTED,names[k]);
            right(2,active?191:199,y+23,ink,values[k]);
            if(active)text(0,194,y+21,GOLD,">");
        }else{
            snprintf(label,sizeof label,"0%d",k+1);
            text(0,30,y+21,active?GOLD:MUTED,label);
            text(width(3,packs[k].name)>118?2:3,54,y+25,ink,packs[k].name);
            if(k==activePack&&(unchangedPack()||queuedPack>=0))right(0,198,y+21,GOLD,queuedPack>=0?"NEXT":"SET");
        }
    }
    if(edit&&packRow==2)glassMark(336,156,q->optic,0);
    else{
        const Gear *g=&gear[edit&&packRow==1?q->second:q->first];
        shadeText(3,221,90,WHITE,g->name);
        snprintf(label,sizeof label,"%02d  /  %s",g->capacity,g->style);
        shadeText(0,222,107,GOLD,label);
    }
    box(21,253,436,1,MUTED,90);
    if(edit){
        const char *hints[]={"Your starting weapon.","Tap B in play to switch slots.",opticInfo[q->optic],
            q->operatorId==0?"Higher speed and shorter slide cooldown.":q->operatorId==1?"Faster radar recharge.":"Extra protection at the cost of speed.",effects[q->perk],"Choose a finish for your primary."};
        text(1,23,279,WHITE,hints[packRow]);
        text(0,23,301,MUTED,"UP / DOWN   FIELD      LEFT / RIGHT   CHANGE");
        key(22,344,"A","SAVE & EQUIP");key(159,344,"X","RENAME");key(281,344,"B","CANCEL");
    }else{
        snprintf(label,sizeof label,"%s    +    %s     /     %s",values[0],values[1],values[2]);
        text(1,23,278,WHITE,label);
        snprintf(label,sizeof label,"%s    /    %s",values[3],values[4]);
        text(0,23,299,GOLD,label);right(0,454,299,MUTED,finishes[q->skin]);
        key(22,344,"A","EQUIP");key(123,344,"X","EDIT");key(228,344,"B","BACK");
        if(packOrigin==HOME)key(330,344,"START","DEPLOY");
    }
}
static void nameMenu(void){
    heading("RENAME","LOADOUT   /   CALLSIGN");
    box(24,66,432,47,INK,197);box(24,112,432,1,GOLD,215);
    text(3,38,97,WHITE,typed);int n=strlen(typed);
    if(n<NAME_LEN)box(40+width(3,typed),98,10,2,GOLD,250);
    char len[24];snprintf(len,sizeof len,"%d / %d",n,NAME_LEN);right(1,440,95,MUTED,len);
    for(int i=0;i<40;i++){
        int x=24+(i%10)*43,y=127+(i/10)*40;
        bool on=i==nameCursor;
        box(x,y,40,37,on?GOLD:INK,on?256:175);
        char ch[2]={i<38?PACK_CHARS[i]:0,0};
        const char *t=i==39?"OK":i==38?"DEL":i==37?"SPC":ch;
        center(i>=37?0:3,x+20,y+(i>=37?23:27),on?INK:WHITE,t);
    }
    if(!nameValid())center(0,240,305,GOLD,"ENTER A NAME");
    key(24,344,"A","TYPE");key(120,344,"X","DELETE");key(228,344,"START","DONE");key(388,344,"B","BACK");
}
