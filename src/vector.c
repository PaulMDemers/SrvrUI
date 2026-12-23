#include <srvros/desk_vector.h>

/* Six fractional bits keep subdivision and clipping identical between tiles.
 * The public coordinate and width limits keep products within int64_t. */
enum { UNIT=64, START=1, CLOSED=2 };
typedef struct desk_vector_slot slot;
typedef struct desk_point point;
struct builder { slot *v; size_t count,capacity,start; };

static int valid(struct desk_canvas *c,struct desk_vector_style s) {
    if(!c || !c->pixels || c->scale>2) return 0;
    int scale=(int)desk_canvas_scale(c);
    return c->width>0 && c->height>0 && c->width<=8192/scale && c->height<=8192/scale &&
           c->stride>=c->width*scale && c->stride<=8192 &&
           s.paint.width>=0 && s.paint.width<=4096 &&
           (unsigned)s.join<=DESK_JOIN_ROUND && (unsigned)s.rule<=DESK_EVEN_ODD;
}
static int convert(point p,point *out) {
    if(p.x < -32767 || p.x>32767 || p.y < -32767 || p.y>32767) return 0;
    *out=(point){p.x*UNIT,p.y*UNIT};
    return 1;
}
static point xy(const slot *v) { return (point){v->x,v->y}; }
static point plus(point a,point b) { return (point){a.x+b.x,a.y+b.y}; }
static point minus(point a,point b) { return (point){a.x-b.x,a.y-b.y}; }
static int64_t dot(point a,point b) { return (int64_t)a.x*b.x+(int64_t)a.y*b.y; }
static point halfway(point a,point b) { return (point){(a.x+b.x)/2,(a.y+b.y)/2}; }

static int append(struct builder *b,point p,int start) {
    if(!start && b->v[b->count-1].x==p.x && b->v[b->count-1].y==p.y) return 0;
    if(b->count==b->capacity) return DESK_VECTOR_FULL;
    if(start) b->start=b->count;
    b->v[b->count++]=(slot){.x=p.x,.y=p.y,.flags=start?START:0};
    return 0;
}
static int flat(point a,point b,point c) {
    point d=minus(plus(a,c),plus(b,b));
    return dot(d,d)<=16*16;
}
/* de Casteljau subdivision. The second differences also detect collinear
 * reversals and loops with coincident endpoints. */
static int curve(struct builder *b,point a,point p,point q,point z,int cubic,int depth) {
    if(!depth || (cubic ? flat(a,p,q) && flat(p,q,z) : flat(a,p,z))) return append(b,z,0);
    point left=halfway(a,p),right=halfway(cubic?q:p,z);
    point u=left,v=right;
    if(cubic) {
        point middle=halfway(p,q);
        u=halfway(left,middle);
        v=halfway(middle,right);
    }
    point mid=halfway(u,v);
    int result=curve(b,a,left,u,mid,cubic,depth-1);
    return result?result:curve(b,mid,cubic?v:right,right,z,cubic,depth-1);
}

/* Solve x + 1/2 >= intersection in physical pixels. Round once, consistently
 * on both sides of a shared edge, including for negative coordinates. */
static int ceil_div(int64_t n,int64_t d) { return (int)(n/d+(n%d>0)); }
static void span(struct desk_canvas *c,struct desk_rect clip,int y,int left,int right,uint32_t color) {
    if(left<clip.x) left=clip.x;
    if(right>clip.x+clip.w) right=clip.x+clip.w;
    if(right<=left) return;
    uint32_t *row=c->pixels+(size_t)y*c->stride;
    for(int x=left;x<right;x++) row[x]=color&0xffffff;
    c->pixel_writes+=(unsigned)(right-left);
}
/* Store scanline crossings in the unused fields of the vertex array. Each
 * edge contributes at most once. Skip horizontal edges and lower endpoints. */
static void fill(struct desk_canvas *c,slot *v,size_t n,uint32_t color,enum desk_fill_rule rule) {
    if(n<3) return;
    struct desk_rect clip=desk_canvas_physical_rect(c,c->clip);
    int unit=UNIT/(int)desk_canvas_scale(c);
    int lo=v[0].y,hi=lo;
    for(size_t i=1;i<n;i++) {
        if(v[i].y<lo) lo=v[i].y;
        if(v[i].y>hi) hi=v[i].y;
    }
    int first=ceil_div(lo-unit/2,unit),end=ceil_div(hi-unit/2,unit);
    if(first<clip.y) first=clip.y;
    if(end>clip.y+clip.h) end=clip.y+clip.h;
    for(int y=first;y<end;y++) {
        int sample=y*unit+unit/2;
        size_t count=0,start=0;
        for(size_t i=0;i<n;i++) {
            if(v[i].flags&START) start=i;
            size_t j=i+1<n && !(v[i+1].flags&START)?i+1:start;
            point a=xy(v+i),b=xy(v+j);
            int winding=1;
            if(a.y>b.y) { point t=b; b=a; a=t; winding=-1; }
            if(sample<a.y || sample>=b.y) continue;
            int64_t dy=b.y-a.y;
            int x=ceil_div((a.x-unit/2)*dy+(int64_t)(sample-a.y)*(b.x-a.x),dy*unit);
            size_t k=count++;
            while(k && v[k-1].crossing>x) {
                v[k].crossing=v[k-1].crossing;
                v[k].winding=v[k-1].winding;
                k--;
            }
            v[k].crossing=x;
            v[k].winding=winding;
        }
        int64_t winding=0;
        for(size_t i=0;i+1<count;i++) {
            winding+=v[i].winding;
            if(rule==DESK_EVEN_ODD ? winding%2!=0 : winding!=0)
                span(c,clip,y,v[i].crossing,v[i+1].crossing,color);
        }
    }
}

static int64_t root(uint64_t n) {
    uint64_t bit=(uint64_t)1<<62, r=0;
    while(bit>n) bit>>=2;
    for(;bit;bit>>=2) {
        if(n>=r+bit) { n-=r+bit; r=(r>>1)+bit; }
        else r>>=1;
    }
    return (int64_t)r;
}
static point normal(point d,int radius) {
    int64_t length=root((uint64_t)dot(d,d)*65536);
    if(!length) return (point){0};
    return (point){(int32_t)((int64_t)d.y*radius*256/length),
                   (int32_t)(-(int64_t)d.x*radius*256/length)};
}
static void quad(struct desk_canvas *c,point a,point b,point d,point e,uint32_t color) {
    slot v[4]={{.x=a.x,.y=a.y},{.x=b.x,.y=b.y},{.x=d.x,.y=d.y},{.x=e.x,.y=e.y}};
    fill(c,v,4,color,DESK_NONZERO);
}
static void disk(struct desk_canvas *c,point p,int radius,uint32_t color) {
    struct desk_rect clip=desk_canvas_physical_rect(c,c->clip);
    int unit=UNIT/(int)desk_canvas_scale(c);
    int first=ceil_div(p.y-radius-unit/2,unit),end=ceil_div(p.y+radius-unit/2,unit);
    if(first<clip.y) first=clip.y;
    if(end>clip.y+clip.h) end=clip.y+clip.h;
    for(int y=first;y<end;y++) {
        int64_t d=y*unit+unit/2-p.y;
        int x=(int)root((uint64_t)((int64_t)radius*radius-d*d));
        span(c,clip,y,ceil_div(p.x-x-unit/2,unit),ceil_div(p.x+x-unit/2,unit),color);
    }
}
static void join(struct desk_canvas *c,point p,point n,point m,int radius,
                 enum desk_join kind,uint32_t color) {
    if(kind==DESK_JOIN_ROUND) { disk(c,p,radius,color); return; }
    int64_t cross=(int64_t)n.x*m.y-(int64_t)n.y*m.x;
    if(!cross) return;
    if(cross<0) { n=minus((point){0},n); m=minus((point){0},m); }
    point a=plus(p,n),b=plus(p,m),tip=b;
    if(kind==DESK_JOIN_MITER) {
        int64_t square=(int64_t)radius*radius,denom=square+dot(n,m);
        /* Limit spikes at acute angles. A bevel is the fallback. */
        if(denom>=square/8) {
            point offset={(int32_t)((n.x+m.x)*square/denom),(int32_t)((n.y+m.y)*square/denom)};
            if(dot(offset,offset)<=16*square) tip=plus(p,offset);
        }
    }
    quad(c,p,a,tip,b,color);
}
static void stroke(struct desk_canvas *c,const slot *v,size_t n,struct desk_vector_style style) {
    if(n<2) return;
    int closed=(v[0].flags&CLOSED)!=0;
    if(closed && v[0].x==v[n-1].x && v[0].y==v[n-1].y) n--;
    if(n<2) return;
    int radius=style.paint.width*(UNIT/2);
    uint32_t color=style.paint.stroke;
    point prev={0},first={0};
    for(size_t i=0;i<(closed?n:n-1);i++) {
        point a=xy(v+i),b=xy(v+(i+1==n?0:i+1));
        point offset=normal(minus(b,a),radius);
        quad(c,plus(a,offset),plus(b,offset),minus(b,offset),minus(a,offset),color);
        if(i) join(c,a,prev,offset,radius,style.join,color);
        else first=offset;
        prev=offset;
    }
    if(closed) join(c,xy(v),prev,first,radius,style.join,color);
}
static int paint(struct desk_canvas *c,struct builder b,struct desk_vector_style s) {
    if(s.paint.filled) fill(c,b.v,b.count,s.paint.fill,s.rule);
    if(s.paint.width) {
        for(size_t i=0;i<b.count;) {
            size_t j=i+1;
            while(j<b.count && !(b.v[j].flags&START)) j++;
            stroke(c,b.v+i,j-i,s);
            i=j;
        }
    }
    return 0;
}
int desk_vector_path(struct desk_canvas *c,const struct desk_vector_command *ops,size_t n,
                     struct desk_vector_style style,struct desk_vector_scratch space) {
    if(!valid(c,style) || (n && !ops) || (space.capacity && !space.slots)) return DESK_VECTOR_INVALID;
    struct builder b={.v=space.slots,.capacity=space.capacity};
    int open=0;
    for(size_t i=0;i<n;i++) {
        const struct desk_vector_command *cmd=ops+i;
        point z,p,q={0};
        if(!open && cmd->op!=DESK_MOVE_TO) return DESK_VECTOR_INVALID;
        if(cmd->op==DESK_CLOSE) {
            b.v[b.start].flags|=CLOSED;
            open=0;
            continue;
        }
        if(!convert(cmd->end,&z)) return DESK_VECTOR_INVALID;
        int status;
        if(cmd->op==DESK_MOVE_TO || cmd->op==DESK_LINE_TO)
            status=append(&b,z,cmd->op==DESK_MOVE_TO);
        else if(cmd->op==DESK_QUAD_TO || cmd->op==DESK_CUBIC_TO) {
            int cubic=cmd->op==DESK_CUBIC_TO;
            if(!convert(cmd->control1,&p) || (cubic && !convert(cmd->control2,&q))) return DESK_VECTOR_INVALID;
            status=curve(&b,xy(b.v+b.count-1),p,q,z,cubic,12);
        } else return DESK_VECTOR_INVALID;
        if(status) return status;
        open=1;
    }
    return paint(c,b,style);
}
static int chain(struct desk_canvas *c,const point *points,size_t n,struct desk_vector_style s,
                 struct desk_vector_scratch space,int closed) {
    if(!valid(c,s) || (n && !points) || (space.capacity && !space.slots)) return DESK_VECTOR_INVALID;
    struct builder b={.v=space.slots,.capacity=space.capacity};
    for(size_t i=0;i<n;i++) {
        point p;
        if(!convert(points[i],&p)) return DESK_VECTOR_INVALID;
        if(append(&b,p,!i)) return DESK_VECTOR_FULL;
    }
    if(closed && b.count) b.v[0].flags|=CLOSED;
    return paint(c,b,s);
}
int desk_polyline(struct desk_canvas *c,const point *p,size_t n,struct desk_vector_style s,
                  struct desk_vector_scratch space) {
    return chain(c,p,n,s,space,0);
}
int desk_polygon(struct desk_canvas *c,const point *p,size_t n,struct desk_vector_style s,
                 struct desk_vector_scratch space) {
    return chain(c,p,n,s,space,1);
}
int desk_line(struct desk_canvas *c,point a,point b,uint32_t color,int32_t width) {
    slot slots[2];
    point p[]={a,b};
    struct desk_vector_style s={.paint={.stroke=color,.width=width}};
    return desk_polyline(c,p,2,s,(struct desk_vector_scratch){slots,2});
}
