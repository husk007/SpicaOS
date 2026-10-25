#include "spica_record_startup.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static spica_store_code_t next_code=SPICA_STORE_MISSING;
static bool mock_finished=false, mock_torn=false, change_source=false, changed_snapshot=false;
static bool changed_ctime=false;
static int inspections=0, publications=0, new_rides=0, continuations=0;
static int last_dirfd=-1;

spica_store_status_t spica_record_recovery_inspect(int d,const char *n,spica_record_recovery_view_t *v)
{
    spica_store_status_t s={next_code,0};
    assert(d==9 && strcmp(n,"previous.srl")==0);
    inspections++;
    memset(v,0,sizeof(*v));
    v->probe_code=next_code;
    v->source.finished=mock_finished;
    v->source.torn_tail=mock_torn;
    v->source.verified_bytes=(next_code==SPICA_STORE_OK || next_code==SPICA_STORE_TORN_TAIL)?45:0;
    v->file_bytes=mock_torn?48:45;
    v->device_id=42;v->inode_id=7;
    v->ctime_sec=9;v->ctime_nsec=changed_ctime?22:21;
    v->source.points=changed_snapshot?2u:1u;
    return s;
}
spica_store_status_t spica_record_recovery_publish(int d,const char *journal,const char *gpx,
    const char *summary,const spica_record_recovery_view_t *v,bool approved,
    spica_record_publish_info_t *p)
{
    spica_store_status_t s={change_source?SPICA_STORE_BUSY:SPICA_STORE_OK,0};
    assert(d==9 && strcmp(journal,"previous.srl")==0);
    assert(strcmp(gpx,"salvaged.gpx")==0 && strcmp(summary,"salvaged.summary")==0);
    assert(approved && v && v->source.verified_bytes==45);
    publications++;
    if (!change_source) {p->recovered=true;p->source=v->source;}
    return s;
}
spica_owner_result_t spica_ride_owner_begin(spica_ride_owner_t *o,int dirfd,
    const char *journal,const char *gpx,const char *summary,
    const spica_ride_config_t *rc,const spica_gpx_config_t *gc,uint32_t step,uint64_t now)
{
    spica_owner_result_t s={SPICA_OK,{SPICA_STORE_OK,0}};
    assert(o && rc && gc && step==5000 && now==100);
    assert(strcmp(journal,"next.srl")==0);
    assert(strcmp(gpx,"next.gpx")==0 && strcmp(summary,"next.summary")==0);
    last_dirfd=dirfd;new_rides++;
    return s;
}
spica_owner_result_t spica_ride_owner_continue(spica_ride_owner_t *o,int dirfd,
    const char *journal,const char *gpx,const char *summary,bool approved,
    const spica_ride_config_t *rc,const spica_gpx_config_t *gc,uint32_t step,uint64_t now)
{
    spica_owner_result_t s={SPICA_OK,{SPICA_STORE_OK,0}};
    assert(o && rc && gc && step==5000 && now==100 && approved);
    assert(dirfd==9 && strcmp(journal,"previous.srl")==0);
    assert(strcmp(gpx,"next.gpx")==0 && strcmp(summary,"next.summary")==0);
    continuations++;
    return s;
}
static void reset(void)
{
    next_code=SPICA_STORE_MISSING;mock_finished=mock_torn=change_source=changed_snapshot=false;
    changed_ctime=false;
    inspections=publications=new_rides=continuations=0;last_dirfd=-1;
}
int main(void)
{
    spica_record_startup_t snap;
    spica_record_publish_info_t pub;
    spica_ride_owner_t owner={0};
    spica_ride_config_t rc={0};spica_gpx_config_t gc={0};
    spica_store_status_t s;
    spica_owner_result_t o;
    reset();
    assert(spica_record_startup_scan(9,"../outside",&snap).code==SPICA_STORE_INVALID);
    assert(!snap.scanned && inspections==0);
    assert(spica_record_startup_scan(9,".",&snap).code==SPICA_STORE_INVALID);
    assert(spica_record_startup_scan(9,"previous.srl",NULL).code==SPICA_STORE_INVALID);
    s=spica_record_startup_scan(9,"previous.srl",&snap);
    assert(s.code==SPICA_STORE_MISSING && snap.scanned && snap.kind==SPICA_STARTUP_ABSENT);
    assert(spica_record_startup_continue(&snap,&owner,"next.gpx","next.summary",true,&rc,&gc,5000,100).code==SPICA_ERR_INVALID);
    assert(spica_record_startup_recover(&snap,"salvaged.gpx","salvaged.summary",true,&pub).code==SPICA_STORE_INVALID);
    o=spica_record_startup_new_ride(&snap,&owner,"next.srl","next.gpx","next.summary",false,&rc,&gc,5000,100);
    assert(o.code==SPICA_OK && new_rides==1 && last_dirfd==9);

    reset(); next_code=SPICA_STORE_OK;
    s=spica_record_startup_scan(9,"previous.srl",&snap);
    assert(s.code==SPICA_STORE_OK && snap.scanned && snap.kind==SPICA_STARTUP_CLEAN_UNFINISHED);
    assert(spica_record_startup_recover(&snap,"salvaged.gpx","salvaged.summary",false,&pub).code==SPICA_STORE_INVALID);
    assert(publications==0);
    assert(spica_record_startup_continue(&snap,&owner,"next.gpx","next.summary",false,&rc,&gc,5000,100).code==SPICA_ERR_INVALID);
    assert(continuations==0);
    changed_snapshot=true;
    o=spica_record_startup_continue(&snap,&owner,"next.gpx","next.summary",true,&rc,&gc,5000,100);
    assert(o.code==SPICA_ERR_IO && o.storage.code==SPICA_STORE_BUSY && continuations==0);
    changed_snapshot=false;
    changed_ctime=true;
    o=spica_record_startup_continue(&snap,&owner,"next.gpx","next.summary",true,&rc,&gc,5000,100);
    assert(o.code==SPICA_ERR_IO && o.storage.code==SPICA_STORE_BUSY && continuations==0);
    changed_ctime=false;
    o=spica_record_startup_continue(&snap,&owner,"next.gpx","next.summary",true,&rc,&gc,5000,100);
    assert(o.code==SPICA_OK && continuations==1 && inspections==4);
    assert(spica_record_startup_new_ride(&snap,&owner,"next.srl","next.gpx","next.summary",false,&rc,&gc,5000,100).code==SPICA_ERR_INVALID);
    assert(new_rides==0);
    assert(spica_record_startup_new_ride(&snap,&owner,"previous.srl","next.gpx","next.summary",true,&rc,&gc,5000,100).code==SPICA_ERR_INVALID);
    s=spica_record_startup_recover(&snap,"salvaged.gpx","salvaged.summary",true,&pub);
    assert(s.code==SPICA_STORE_OK && publications==1 && pub.recovered);
    change_source=true;
    assert(spica_record_startup_recover(&snap,"salvaged.gpx","salvaged.summary",true,&pub).code==SPICA_STORE_BUSY);
    change_source=false;
    assert(spica_record_startup_new_ride(&snap,&owner,"next.srl","next.gpx","next.summary",true,&rc,&gc,5000,100).code==SPICA_OK);

    reset(); next_code=SPICA_STORE_TORN_TAIL;mock_torn=true;
    s=spica_record_startup_scan(9,"previous.srl",&snap);
    assert(s.code==SPICA_STORE_TORN_TAIL && snap.scanned && snap.kind==SPICA_STARTUP_TORN_UNFINISHED);
    assert(spica_record_startup_continue(&snap,&owner,"next.gpx","next.summary",true,&rc,&gc,5000,100).code==SPICA_ERR_INVALID);
    assert(spica_record_startup_recover(&snap,"salvaged.gpx","salvaged.summary",true,&pub).code==SPICA_STORE_OK);
    mock_finished=true;
    assert(spica_record_startup_scan(9,"previous.srl",&snap).code==SPICA_STORE_CORRUPT);
    assert(!snap.scanned && snap.kind==SPICA_STARTUP_UNSAFE);

    reset(); next_code=SPICA_STORE_OK;mock_finished=true;
    s=spica_record_startup_scan(9,"previous.srl",&snap);
    assert(s.code==SPICA_STORE_OK && snap.scanned && snap.kind==SPICA_STARTUP_FINISHED);
    assert(spica_record_startup_continue(&snap,&owner,"next.gpx","next.summary",true,&rc,&gc,5000,100).code==SPICA_ERR_INVALID);
    assert(spica_record_startup_recover(&snap,"salvaged.gpx","salvaged.summary",true,&pub).code==SPICA_STORE_INVALID);
    assert(spica_record_startup_new_ride(&snap,&owner,"next.srl","next.gpx","next.summary",false,&rc,&gc,5000,100).code==SPICA_OK);

    reset(); next_code=SPICA_STORE_CORRUPT;
    s=spica_record_startup_scan(9,"previous.srl",&snap);
    assert(s.code==SPICA_STORE_CORRUPT && !snap.scanned && snap.kind==SPICA_STARTUP_UNSAFE);
    assert(spica_record_startup_new_ride(&snap,&owner,"next.srl","next.gpx","next.summary",true,&rc,&gc,5000,100).code==SPICA_ERR_INVALID);
    assert(spica_record_startup_recover(&snap,"salvaged.gpx","salvaged.summary",true,&pub).code==SPICA_STORE_INVALID);
    puts("Spica record startup policy mock fixture: PASS");
    return 0;
}
