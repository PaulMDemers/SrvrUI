#include <srvros/desk_repeat.h>
#include <assert.h>
static void build(size_t i,struct desk_rect r,void *ctx){size_t *n=ctx;assert(i==*n);assert(r.y==(int)i*10);++*n;}
int main(void){size_t n=0;struct desk_layout_item scratch[3],item={.minimum=10,.align=DESK_STRETCH};struct desk_rect frames[3];assert(desk_repeat_stack((struct desk_rect){0,0,20,30},(struct desk_stack){.axis=DESK_VERTICAL},item,3,scratch,frames,3,build,&n)==0);assert(n==3);assert(desk_repeat_stack((struct desk_rect){0},(struct desk_stack){0},item,3,scratch,frames,2,build,&n)==DESK_LAYOUT_INVALID);return 0;}
