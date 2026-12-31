/* UI uses the trainer's persistent registered options, not a second config. */
#define SX __attribute__((section(".bodytext")))
static int screenshot_on=-1,screenshot_key=-1;
static const char *screenshot_choices[13];
extern void (*screenshot_poll)(unsigned int);
static SX void screenshot_register(void){
 add_row("plus.screenshot.enabled",15,"Screenshots","Enable screenshots",0,0,0,1,0,
         "Capture the visible game window using the selected keyboard hotkey. Files go to the Plus Screenshots folder.");
 screenshot_choices[0]="Print Screen";
 screenshot_choices[1]="F1";screenshot_choices[2]="F2";screenshot_choices[3]="F3";screenshot_choices[4]="F4";
 screenshot_choices[5]="F5";screenshot_choices[6]="F6";screenshot_choices[7]="F7";screenshot_choices[8]="F8";
 screenshot_choices[9]="F9";screenshot_choices[10]="F10";screenshot_choices[11]="F11";screenshot_choices[12]="F12";
 Row r={"plus.screenshot.hotkey",15,"Screenshots","Screenshot hotkey",4,0,0,12,0,
 "Print Screen by default. Function keys may already be assigned to other trainers or game actions.",screenshot_choices,13,0x20};
 register_rows(&r,1);
}
static SX void screenshot_bind(void){
 screenshot_on=lookup("plus.screenshot.enabled");screenshot_key=lookup("plus.screenshot.hotkey");
 if(screenshot_on>=0)set_avail(screenshot_on,1,0);
 if(screenshot_key>=0)set_avail(screenshot_key,1,0);
}
static SX void screenshot_tick(void){
 if(!screenshot_poll)return;
 unsigned vk=0;
 if(screenshot_on>=0&&screenshot_key>=0&&get_bool(screenshot_on)&&!game_loading&&!game_blocked()&&game_player()){
   float v=get_value(screenshot_key);
   /* No unsafe conversion on an invalid saved configuration. */
   if(v>=0&&v<=12){unsigned k=(unsigned)(v+0.5f);vk=k?0x6f+k:0x2c;}
 }
 screenshot_poll(vk);
}
