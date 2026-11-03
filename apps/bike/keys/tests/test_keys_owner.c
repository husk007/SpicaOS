#include "spica_keys_owner.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned pauses, resumes, stops, rects, texts;
static spica_result_t forced_result = SPICA_OK;
static char labels[3][48];

spica_owner_result_t spica_record_runtime_pause(spica_record_runtime_t *r,
                                                uint64_t now)
{
    assert(now >= 1000u);
    ++pauses;
    if (forced_result == SPICA_OK)
        r->owner.ride.metrics.state = SPICA_RIDE_PAUSED;
    return (spica_owner_result_t){.code=forced_result};
}
spica_owner_result_t spica_record_runtime_resume(spica_record_runtime_t *r,
                                                 uint64_t now)
{
    assert(now >= 1000u);
    ++resumes;
    if (forced_result == SPICA_OK)
        r->owner.ride.metrics.state = SPICA_RIDE_RECORDING;
    return (spica_owner_result_t){.code=forced_result};
}
spica_owner_result_t spica_record_runtime_stop(spica_record_runtime_t *r,
                                               uint64_t now)
{
    assert(now >= 1000u);
    ++stops;
    if (forced_result == SPICA_OK) {
        r->state = SPICA_RUNTIME_COMPLETE;
        r->owner.state = SPICA_OWNER_COMPLETE;
        r->owner.ride.metrics.state = SPICA_RIDE_STOPPED;
    }
    return (spica_owner_result_t){.code=forced_result};
}
spica_frame_t spica_canvas_frame(const spica_canvas_t *c)
{
    spica_frame_t f = {c->pixels,c->width,c->height,c->stride_pixels*2u,
                       SPICA_PIXEL_RGB565};
    return f;
}
void spica_canvas_rect(spica_canvas_t *c,int32_t x,int32_t y,int32_t w,int32_t h,uint16_t color)
{(void)c;(void)x;(void)y;(void)w;(void)h;(void)color;++rects;}
size_t spica_canvas_text(spica_canvas_t *c,int32_t x,int32_t y,const char *value,size_t max,uint8_t scale,uint16_t color)
{(void)c;(void)x;(void)y;(void)max;(void)scale;(void)color;if(texts<3u)snprintf(labels[texts],sizeof(labels[0]),"%s",value);++texts;return strlen(value);}

static spica_result_t send(spica_keys_owner_t *a,spica_record_runtime_t *r,
                           spica_input_action_t action,bool down,bool repeat,
                           uint64_t when,spica_keys_intent_t *intent)
{
    spica_input_event_t e = {action,down,repeat,when};
    return spica_keys_owner_input(a,r,&e,when,intent);
}

int main(void)
{
    spica_keys_owner_t bridge;
    spica_record_runtime_t runtime = {0};
    spica_keys_intent_t intent;
    static uint16_t pixels[320u * 480u];
    spica_canvas_t canvas = {pixels,320u * 480u,320u,320u,480u};
    spica_keys_owner_init(&bridge);
    runtime.state = SPICA_RUNTIME_AWAITING_CHOICE;
    assert(send(&bridge,&runtime,SPICA_INPUT_START_STOP,true,false,1000u,&intent)==SPICA_ERR_AGAIN);
    assert(pauses==0u && stops==0u);
    runtime.state = SPICA_RUNTIME_RECORDING;
    runtime.owner.state = SPICA_OWNER_ACTIVE;
    runtime.owner.ride.metrics.state = SPICA_RIDE_RECORDING;
    assert(send(&bridge,&runtime,SPICA_INPUT_PAGE_NEXT,true,false,1001u,&intent)==SPICA_OK);
    assert(intent==SPICA_KEYS_VIEW_CHANGED && bridge.keys.data_page==1u);
    assert(send(&bridge,&runtime,SPICA_INPUT_PAGE_NEXT,false,false,1002u,&intent)==SPICA_ERR_AGAIN);
    assert(send(&bridge,&runtime,SPICA_INPUT_START_STOP,true,false,1003u,&intent)==SPICA_OK);
    assert(intent==SPICA_KEYS_PAUSE && pauses==1u && stops==0u);
    assert(send(&bridge,&runtime,SPICA_INPUT_START_STOP,false,false,1004u,&intent)==SPICA_ERR_AGAIN);
    assert(send(&bridge,&runtime,SPICA_INPUT_START_STOP,true,false,1005u,&intent)==SPICA_OK);
    assert(intent==SPICA_KEYS_RESUME && resumes==1u);
    assert(send(&bridge,&runtime,SPICA_INPUT_START_STOP,false,false,1006u,&intent)==SPICA_ERR_AGAIN);
    assert(send(&bridge,&runtime,SPICA_INPUT_BACK,true,false,1007u,&intent)==SPICA_OK);
    assert(intent==SPICA_KEYS_STOP_ARMED);
    assert(spica_keys_owner_stop_pending(&bridge,&runtime));
    assert(spica_keys_owner_draw_stop(&bridge,&runtime,&canvas));
    assert(rects==2u && texts==3u);
    assert(strcmp(labels[0],"STOP RIDE?")==0);
    assert(send(&bridge,&runtime,SPICA_INPUT_CONFIRM,true,false,1008u,&intent)==SPICA_ERR_AGAIN);
    assert(stops==0u && intent==SPICA_KEYS_NONE);
    assert(send(&bridge,&runtime,SPICA_INPUT_CONFIRM,false,false,1009u,&intent)==SPICA_ERR_AGAIN);
    assert(send(&bridge,&runtime,SPICA_INPUT_BACK,false,false,1010u,&intent)==SPICA_ERR_AGAIN);
    assert(send(&bridge,&runtime,SPICA_INPUT_CONFIRM,true,true,1011u,&intent)==SPICA_ERR_AGAIN);
    assert(send(&bridge,&runtime,SPICA_INPUT_CONFIRM,true,false,1012u,&intent)==SPICA_OK);
    assert(intent==SPICA_KEYS_STOP && stops==1u && runtime.state==SPICA_RUNTIME_COMPLETE);
    assert(!spica_keys_owner_stop_pending(&bridge,&runtime));
    assert(spica_keys_owner_draw_stop(&bridge, &runtime, &canvas));
    assert(rects == 2u && texts == 3u);
    assert(send(&bridge,&runtime,SPICA_INPUT_CONFIRM,true,false,1013u,&intent)==SPICA_ERR_AGAIN);
    assert(stops==1u);
    spica_keys_owner_init(&bridge);
    runtime.state=SPICA_RUNTIME_RECORDING;
    runtime.owner.state=SPICA_OWNER_ACTIVE;
    runtime.owner.ride.metrics.state=SPICA_RIDE_RECORDING;
    forced_result=SPICA_ERR_IO;
    assert(send(&bridge,&runtime,SPICA_INPUT_START_STOP,true,false,2000u,&intent)==SPICA_ERR_IO);
    assert(bridge.faulted && intent==SPICA_KEYS_NONE);
    forced_result=SPICA_OK;
    assert(send(&bridge,&runtime,SPICA_INPUT_START_STOP,false,false,2001u,&intent)==SPICA_ERR_INVALID);
    assert(pauses==2u);
    spica_keys_owner_init(&bridge);
    assert(send(&bridge,&runtime,SPICA_INPUT_BACK,true,false,3000u,&intent)==SPICA_OK);
    assert(send(&bridge,&runtime,SPICA_INPUT_CONFIRM,true,false,3001u,&intent)==SPICA_ERR_AGAIN);
    assert(send(&bridge,&runtime,SPICA_INPUT_BACK,false,false,3002u,&intent)==SPICA_ERR_AGAIN);
    assert(send(&bridge,&runtime,SPICA_INPUT_PAGE_NEXT,true,false,3003u,&intent)==SPICA_OK);
    assert(!spica_keys_owner_stop_pending(&bridge,&runtime));
    assert(send(&bridge,&runtime,SPICA_INPUT_CONFIRM,false,false,3004u,&intent)==SPICA_ERR_AGAIN);
    assert(send(&bridge,&runtime,SPICA_INPUT_CONFIRM,true,false,3005u,&intent)==SPICA_ERR_AGAIN);
    assert(stops==1u);
    spica_keys_owner_init(&bridge);
    assert(send(&bridge,&runtime,SPICA_INPUT_START_STOP,true,false,4001u,&intent)==SPICA_OK);
    {
        spica_input_event_t delayed = {SPICA_INPUT_START_STOP, false, false, 4000u};
        assert(spica_keys_owner_input(&bridge, &runtime, &delayed, 4001u,
                                      &intent) == SPICA_ERR_AGAIN);
    }
    assert(send(&bridge,&runtime,SPICA_INPUT_START_STOP,true,false,4001u,&intent)==SPICA_ERR_AGAIN);
    assert(pauses==3u);
    puts("SpicaBike live key-owner bridge replay: PASS");
    return 0;
}
