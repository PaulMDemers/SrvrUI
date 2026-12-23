#include <srvros/desk_grid.h>
#include <assert.h>
int main(void) {
    const struct desk_grid_track cols[]={{DESK_GRID_FIXED,20},{DESK_GRID_WEIGHT,1},{DESK_GRID_WEIGHT,2}};
    const struct desk_grid_track rows[]={{DESK_GRID_AUTO,0},{DESK_GRID_FIXED,10}};
    const struct desk_grid_item items[]={
        {.column=0,.row=0,.column_span=2,.row_span=1,.preferred_height=40},
        {.column=2,.row=1,.column_span=1,.row_span=1}
    };
    struct desk_rect out[2]={{0}}; int32_t h=0;
    assert(desk_grid_layout((struct desk_rect){0,0,100,20},cols,3,rows,2,2,3,items,2,out,2,&h)==DESK_LAYOUT_OK);
    assert(h==53 && out[0].w==47 && out[0].h==40 && out[1].x==49 && out[1].w==51);
    struct desk_grid_item invalid=items[0]; invalid.column_span=4;
    out[0]=(struct desk_rect){7,7,7,7}; h=7;
    assert(desk_grid_layout((struct desk_rect){0,0,100,20},cols,3,rows,2,2,3,&invalid,1,out,1,&h)==DESK_LAYOUT_INVALID);
    assert(out[0].x==7 && h==7);
    const struct desk_grid_track autos[]={{DESK_GRID_AUTO,0},{DESK_GRID_AUTO,0}};
    const struct desk_grid_track auto_row[]={{DESK_GRID_AUTO,0}};
    struct desk_grid_item spans[]={
        {.column_span=2,.row_span=1,.preferred_width=100},
        {.column_span=1,.row_span=1,.preferred_width=90}
    };
    assert(desk_grid_layout((struct desk_rect){0,0,100,0},autos,2,auto_row,1,0,0,spans,2,out,2,&h)==0);
    assert(out[0].w==100 && out[1].w==95 && out[0].w-out[1].w==5);
    struct desk_grid_item tmp=spans[0]; spans[0]=spans[1]; spans[1]=tmp;
    assert(desk_grid_layout((struct desk_rect){0,0,100,0},autos,2,auto_row,1,0,0,spans,2,out,2,&h)==0);
    assert(out[0].w==95 && out[1].w==100 && out[1].w-out[0].w==5);
    struct desk_grid_item label={.column_span=1,.row_span=1,.text="A wrapped label with several words",.font=&desk_font_16,.max_lines=20};
    const struct desk_grid_track weight[]={{DESK_GRID_WEIGHT,1}};
    assert(desk_grid_layout((struct desk_rect){0,0,200,0},weight,1,auto_row,1,0,0,&label,1,out,1,&h)==0);
    int wide=h;
    assert(desk_grid_layout((struct desk_rect){0,0,50,0},weight,1,auto_row,1,0,0,&label,1,out,1,&h)==0);
    assert(h>wide);
    label.preferred_height=h+10;
    assert(desk_grid_layout((struct desk_rect){0,0,50,0},weight,1,auto_row,1,0,0,&label,1,out,1,&h)==0 && h==label.preferred_height);
    out[0]=(struct desk_rect){7,7,7,7}; h=7;
    assert(desk_grid_layout((struct desk_rect){0,0,100,20},cols,3,rows,2,2,3,items,2,out,1,&h)==DESK_LAYOUT_INVALID);
    assert(out[0].x==7 && h==7);
    assert(desk_grid_layout((struct desk_rect){INT32_MAX,0,1,20},cols,3,rows,2,2,3,items,2,out,2,&h)==DESK_LAYOUT_INVALID);
    assert(out[0].x==7 && h==7);
    return 0;
}
