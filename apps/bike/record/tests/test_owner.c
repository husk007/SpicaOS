#include "spica_record_owner.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int began, resumed, appended, paused_samples, checkpoints, finished, closed, published, summarized, summary_unknown, gaps;
static bool fail_begin, fail_resume, fail_append, fail_checkpoint, fail_finish, fail_close;
static bool fail_publish, fail_summary, filter_sample, invalid_utc, auto_pause;
static bool published_recovered, published_unfinished;
static int summary_state;

static void reset_fake(void)
{
    began = resumed = appended = paused_samples = checkpoints = finished = closed = published = summarized = summary_unknown = gaps = 0;
    fail_begin = fail_resume = fail_append = fail_checkpoint = fail_finish = fail_close = false;
    fail_publish = fail_summary = filter_sample = invalid_utc = auto_pause = false;
    published_recovered = published_unfinished = false;
    summary_state = -1;
}
static spica_record_result_t rec(spica_result_t code)
{
    spica_record_result_t r = {code, {code == SPICA_ERR_IO ? SPICA_STORE_NO_SPACE : SPICA_STORE_OK,
                                     code == SPICA_ERR_IO ? 28 : 0}};
    return r;
}
static spica_store_status_t store(bool fail)
{
    spica_store_status_t s = {fail ? SPICA_STORE_BUSY : SPICA_STORE_OK, fail ? 17 : 0};
    return s;
}
spica_result_t spica_ride_init(spica_ride_t *r,const spica_ride_config_t *c)
{ if (!r || !c || c->max_step_speed_mps <= 0) return SPICA_ERR_INVALID;
  memset(r,0,sizeof(*r)); r->config=*c; return SPICA_OK; }
spica_result_t spica_ride_prepare(spica_ride_t *r,uint64_t t)
{ r->metrics.state=SPICA_RIDE_READY; r->last_clock_ms=t; return SPICA_OK; }
spica_result_t spica_ride_start(spica_ride_t *r,uint64_t t)
{ if (r->metrics.state!=SPICA_RIDE_READY || t<r->last_clock_ms) return SPICA_ERR_INVALID;
  r->metrics.state=SPICA_RIDE_RECORDING; return SPICA_OK; }
spica_result_t spica_ride_tick(spica_ride_t *r,uint64_t t)
{ if(t<r->last_clock_ms) return SPICA_ERR_INVALID;
  r->last_clock_ms=t;
  if(r->metrics.gps_fresh && r->have_last_fix &&
     t-r->last_fix_ms>r->config.stale_after_ms) r->metrics.gps_fresh=false;
  return SPICA_OK; }
spica_result_t spica_ride_pause(spica_ride_t *r,uint64_t t)
{ if(r->metrics.state!=SPICA_RIDE_RECORDING || spica_ride_tick(r,t)!=SPICA_OK) return SPICA_ERR_INVALID;
  r->metrics.state=SPICA_RIDE_PAUSED; return SPICA_OK; }
spica_result_t spica_ride_resume(spica_ride_t *r,uint64_t t)
{ if(r->metrics.state!=SPICA_RIDE_PAUSED || spica_ride_tick(r,t)!=SPICA_OK) return SPICA_ERR_INVALID;
  r->metrics.state=SPICA_RIDE_RECORDING; return SPICA_OK; }
spica_result_t spica_ride_stop(spica_ride_t *r,uint64_t t)
{ if((r->metrics.state!=SPICA_RIDE_RECORDING && r->metrics.state!=SPICA_RIDE_PAUSED) || spica_ride_tick(r,t)!=SPICA_OK) return SPICA_ERR_INVALID;
  r->metrics.state=SPICA_RIDE_STOPPED; return SPICA_OK; }
spica_result_t spica_ride_on_fix(spica_ride_t *r,const spica_gps_fix_t *f,uint64_t t)
{ if(spica_ride_tick(r,t)!=SPICA_OK) return SPICA_ERR_INVALID;
  if(!f->valid || f->stale) {r->metrics.gps_fresh=false;return SPICA_ERR_INVALID;}
  r->metrics.gps_fresh=true;
  r->have_last_fix=true; r->last_fix_ms=t;
  if(auto_pause) {r->metrics.state=SPICA_RIDE_PAUSED; r->metrics.auto_paused=true;}
  else if(r->metrics.auto_paused) {r->metrics.state=SPICA_RIDE_RECORDING;r->metrics.auto_paused=false;}
  return SPICA_OK; }
const spica_ride_metrics_t *spica_ride_metrics(const spica_ride_t *r){return &r->metrics;}
void spica_gpx_break_segment(spica_gpx_writer_t *w)
{ if(w && w->have_point) {w->segment_break=true;gaps++;} }
void spica_record_init(spica_recorder_t *r){memset(r,0,sizeof(*r));r->journal.fd=-1;}
spica_record_result_t spica_record_begin(spica_recorder_t *r,int d,const char *name,const spica_gpx_config_t *c,uint32_t step,uint64_t t)
{ (void)d;(void)c;(void)step;(void)t;assert(strcmp(name,"ride.srl")==0);began++;
  if(fail_begin) return rec(SPICA_ERR_IO);
  r->open=true;r->last_checkpoint_ms=t;r->checkpoint_interval_ms=step;
  return rec(SPICA_OK); }
spica_record_result_t spica_record_resume(spica_recorder_t *r,int d,const char *name,const spica_gpx_config_t *c,uint32_t step,uint64_t t)
{ (void)d;(void)c;(void)step;(void)t; assert(strcmp(name,"ride.srl")==0);resumed++;
  if(fail_resume)return rec(SPICA_ERR_IO);
  r->open=true;r->last_checkpoint_ms=t;r->checkpoint_interval_ms=step;
  return rec(SPICA_OK); }
spica_record_result_t spica_record_fix(spica_recorder_t *r,const spica_gps_fix_t *f,bool recording,uint64_t t)
{ if(!recording){assert(f==NULL || f->valid); paused_samples++;return rec(SPICA_ERR_AGAIN);}
  if(!f) {
    /* Model the real recorder's invalid-fix checkpoint policy. No append. */
    if(r->pending_checkpoint && t >= r->last_checkpoint_ms &&
       (!r->codec.have_point || t >= r->codec.last_monotonic_ms) &&
       t - r->last_checkpoint_ms >= r->checkpoint_interval_ms) {
      spica_record_result_t sync=spica_record_checkpoint(r,t);
      if(sync.code != SPICA_OK)return sync;
    }
    return rec(SPICA_ERR_INVALID);
  }
  appended++;if(fail_append)return rec(SPICA_ERR_IO);
  if(invalid_utc)return rec(SPICA_ERR_INVALID);
  if(!filter_sample){r->codec.have_point=true;r->codec.segment_break=false;r->codec.last_monotonic_ms=t;r->pending_checkpoint=true;}
  return rec(filter_sample?SPICA_ERR_AGAIN:SPICA_OK); }
spica_record_result_t spica_record_checkpoint(spica_recorder_t *r,uint64_t t)
{ checkpoints++;
  if(fail_checkpoint)return rec(SPICA_ERR_IO);
  r->pending_checkpoint=false; r->last_checkpoint_ms=t;
  return rec(SPICA_OK); }
spica_record_result_t spica_record_finish(spica_recorder_t *r,uint64_t t)
{ (void)r;(void)t;finished++;return rec(fail_finish?SPICA_ERR_IO:SPICA_OK); }
spica_record_result_t spica_record_close(spica_recorder_t *r)
{ closed++;r->open=false;return rec(fail_close?SPICA_ERR_IO:SPICA_OK); }
spica_store_status_t spica_record_publish(int d,const char *journal,const char *gpx,bool recovery,spica_record_publish_info_t *p)
{(void)d; assert(strcmp(journal,"ride.srl")==0 && strcmp(gpx,"ride.gpx")==0 && !recovery); published++;
 if(fail_publish)return store(true);
 memset(p,0,sizeof(*p));p->source.finished=!published_unfinished;
 p->recovered=published_recovered;return store(false);}
spica_store_status_t spica_record_summary_save(int d,const char *gpx,const char *name,const spica_record_publish_info_t *p,const spica_ride_metrics_t *metrics)
{(void)d; assert(strcmp(gpx,"ride.gpx")==0 && strcmp(name,"ride.summary")==0);
 assert(p->source.finished && !p->recovered && metrics); summarized++;summary_state=(int)metrics->state;
 return store(fail_summary);}

spica_store_status_t spica_record_summary_save_continued(int d,const char *gpx,const char *name,const spica_record_publish_info_t *p)
{ (void)d; assert(strcmp(gpx,"ride.gpx")==0 && strcmp(name,"ride.summary")==0);
  assert(p->source.finished && !p->recovered); summarized++;summary_unknown++;
  return store(fail_summary); }

static spica_ride_config_t ride_cfg(void){ spica_ride_config_t c={0}; c.max_step_speed_mps=40;c.stale_after_ms=3000u;return c; }
static spica_gpx_config_t gpx_cfg(void){spica_gpx_config_t c={0};c.max_step_speed_mps=40;return c;}
static spica_gps_fix_t good_fix(void){spica_gps_fix_t f={0};f.valid=true;f.utc_ms=1792000000000LL;return f;}
static spica_owner_result_t start(spica_ride_owner_t *o)
{spica_ride_config_t rc=ride_cfg();spica_gpx_config_t gc=gpx_cfg();
 spica_ride_owner_init(o);return spica_ride_owner_begin(o,3,"ride.srl","ride.gpx","ride.summary",&rc,&gc,1000,100);}
int main(void)
{
    spica_ride_owner_t owner;
    spica_owner_result_t outcome;
    spica_gps_fix_t f=good_fix();
    spica_ride_config_t rc=ride_cfg();spica_gpx_config_t gc=gpx_cfg();
    reset_fake();outcome=start(&owner);assert(outcome.code==SPICA_OK && began==1 && owner.state==SPICA_OWNER_ACTIVE);
    assert(spica_ride_owner_has_full_trip_metrics(&owner));
    outcome=spica_ride_owner_fix(&owner,&f,200);assert(outcome.code==SPICA_OK && appended==1);
    outcome=spica_ride_owner_pause(&owner,300);assert(outcome.code==SPICA_OK && paused_samples==1 && checkpoints==1);
    outcome=spica_ride_owner_resume(&owner,400);assert(outcome.code==SPICA_OK);
    filter_sample=true;outcome=spica_ride_owner_fix(&owner,&f,500);assert(outcome.code==SPICA_ERR_AGAIN && owner.state==SPICA_OWNER_ACTIVE);
    outcome=spica_ride_owner_stop(&owner,600);assert(outcome.code==SPICA_OK && owner.state==SPICA_OWNER_COMPLETE && finished==1 && closed==1 && published==1 && summarized==1 && summary_state==SPICA_RIDE_STOPPED);
    assert(spica_ride_owner_stop(&owner,700).code==SPICA_ERR_INVALID);

    reset_fake();assert(start(&owner).code==SPICA_OK);auto_pause=true;
    outcome=spica_ride_owner_fix(&owner,&f,150);assert(outcome.code==SPICA_ERR_AGAIN && paused_samples==1 && checkpoints==1);
    auto_pause=false;outcome=spica_ride_owner_fix(&owner,&f,200);assert(outcome.code==SPICA_OK && appended==1);
    assert(spica_ride_owner_interrupt(&owner).code==SPICA_OK && owner.state==SPICA_OWNER_INTERRUPTED && closed==1 && published==0);

    reset_fake();fail_begin=true;outcome=start(&owner);
    assert(outcome.code==SPICA_ERR_IO && outcome.storage.code==SPICA_STORE_NO_SPACE && owner.state==SPICA_OWNER_FAILED && published==0);
    reset_fake();assert(start(&owner).code==SPICA_OK);fail_append=true;
    outcome=spica_ride_owner_fix(&owner,&f,200);assert(outcome.code==SPICA_ERR_IO && outcome.storage.code==SPICA_STORE_NO_SPACE && closed==1 && owner.state==SPICA_OWNER_FAILED);
    assert(spica_ride_owner_stop(&owner,300).code==SPICA_ERR_INVALID);

    reset_fake();assert(start(&owner).code==SPICA_OK);fail_checkpoint=true;
    outcome=spica_ride_owner_pause(&owner,200);assert(outcome.code==SPICA_ERR_IO && closed==1 && owner.state==SPICA_OWNER_FAILED);
    reset_fake();assert(start(&owner).code==SPICA_OK);invalid_utc=true;
    outcome=spica_ride_owner_fix(&owner,&f,200);assert(outcome.code==SPICA_ERR_INVALID && owner.state==SPICA_OWNER_ACTIVE);
    assert(spica_ride_owner_interrupt(&owner).code==SPICA_OK);
    reset_fake();assert(start(&owner).code==SPICA_OK);
    f=good_fix();assert(spica_ride_owner_fix(&owner,&f,150).code==SPICA_OK);
    invalid_utc=true;
    assert(spica_ride_owner_fix(&owner,&f,200).code==SPICA_ERR_INVALID);
    assert(gaps==1 && owner.recorder.codec.segment_break);
    assert(spica_ride_owner_interrupt(&owner).code==SPICA_OK);
    reset_fake();assert(start(&owner).code==SPICA_OK);fail_finish=true;
    outcome=spica_ride_owner_stop(&owner,200);assert(outcome.code==SPICA_ERR_IO && owner.state==SPICA_OWNER_FAILED && closed==1 && published==0);
    reset_fake();assert(start(&owner).code==SPICA_OK);fail_close=true;
    outcome=spica_ride_owner_stop(&owner,200);assert(outcome.code==SPICA_ERR_IO && owner.state==SPICA_OWNER_FAILED && published==0);
    reset_fake();assert(start(&owner).code==SPICA_OK);fail_publish=true;
    outcome=spica_ride_owner_stop(&owner,200);assert(outcome.code==SPICA_ERR_IO && outcome.storage.code==SPICA_STORE_BUSY && owner.state==SPICA_OWNER_FAILED && summarized==0);
    reset_fake();assert(start(&owner).code==SPICA_OK);fail_summary=true;
    outcome=spica_ride_owner_stop(&owner,200);assert(outcome.code==SPICA_ERR_IO && owner.state==SPICA_OWNER_FAILED && published==1 && summarized==1);

    /* Publication has already succeeded; bad publisher metadata is not a
     * harmless INVALID or a storage-OK result. Never write a sidecar or
     * attempt to publish the same GPX again. */
    reset_fake();assert(start(&owner).code==SPICA_OK);published_recovered=true;
    outcome=spica_ride_owner_stop(&owner,200);
    assert(outcome.code==SPICA_ERR_IO &&
           outcome.storage.code==SPICA_STORE_DURABILITY_UNKNOWN &&
           owner.state==SPICA_OWNER_FAILED && published==1 && summarized==0);
    assert(spica_ride_owner_stop(&owner,300).code==SPICA_ERR_INVALID && published==1);

    reset_fake();assert(start(&owner).code==SPICA_OK);published_unfinished=true;
    outcome=spica_ride_owner_stop(&owner,200);
    assert(outcome.code==SPICA_ERR_IO &&
           outcome.storage.code==SPICA_STORE_DURABILITY_UNKNOWN &&
           owner.state==SPICA_OWNER_FAILED && published==1 && summarized==0);
    assert(spica_ride_owner_stop(&owner,300).code==SPICA_ERR_INVALID && published==1);

    reset_fake();spica_ride_owner_init(&owner);
    outcome=spica_ride_owner_begin(&owner,3,"../evil","ride.gpx","ride.summary",&rc,&gc,1000,100);
    assert(outcome.code==SPICA_ERR_INVALID && owner.state==SPICA_OWNER_NEW && began==0);
    outcome=spica_ride_owner_begin(&owner,3,"ride.srl","ride.txt","ride.summary",&rc,&gc,1000,100);
    assert(outcome.code==SPICA_ERR_INVALID && owner.state==SPICA_OWNER_NEW && began==0);
    outcome=spica_ride_owner_begin(&owner,3,"ride.srl","ride.gpx","ride.summary",&rc,&gc,0,100);
    assert(outcome.code==SPICA_ERR_INVALID && owner.state==SPICA_OWNER_NEW && began==0);
    /* Invalid/stale GPS after an accepted point breaks the next GPX segment,
     * without checkpointing or appending a rejected sample. Clock rollback
     * must not be mistaken for a lost GPS fix. */
    reset_fake();assert(start(&owner).code==SPICA_OK);
    f=good_fix();assert(spica_ride_owner_fix(&owner,&f,200).code==SPICA_OK);
    f.valid=false;
    assert(spica_ride_owner_fix(&owner,&f,250).code==SPICA_ERR_INVALID);
    assert(gaps==1 && owner.recorder.codec.segment_break && appended==1);
    f.valid=true;f.stale=true;
    assert(spica_ride_owner_fix(&owner,&f,300).code==SPICA_ERR_INVALID);
    assert(gaps==2 && appended==1 && checkpoints==0);
    f.stale=false;
    assert(spica_ride_owner_fix(&owner,&f,350).code==SPICA_OK);
    assert(!owner.recorder.codec.segment_break);
    assert(spica_ride_owner_fix(&owner,&f,340).code==SPICA_ERR_INVALID);
    assert(gaps==2);
    assert(spica_ride_owner_interrupt(&owner).code==SPICA_OK);

    /* Ride-layer invalid GPS must not starve a dirty GPX journal of fsync.
     * A not-yet-due rejected fix does nothing; the deadline sync keeps
     * INVALID, never appends the bad sample and is not repeated on a clean
     * journal. An I/O fault instead closes and fails the owning session. */
    reset_fake();assert(start(&owner).code==SPICA_OK);
    f=good_fix();assert(spica_ride_owner_fix(&owner,&f,200u).code==SPICA_OK);
    assert(owner.recorder.pending_checkpoint && checkpoints==0);
    f.valid=false;
    assert(spica_ride_owner_fix(&owner,&f,1099u).code==SPICA_ERR_INVALID);
    assert(checkpoints==0 && appended==1 && owner.recorder.pending_checkpoint);
    assert(spica_ride_owner_fix(&owner,&f,1100u).code==SPICA_ERR_INVALID);
    assert(checkpoints==1 && !owner.recorder.pending_checkpoint &&
           owner.recorder.last_checkpoint_ms==1100u && appended==1 &&
           owner.state==SPICA_OWNER_ACTIVE);
    assert(spica_ride_owner_fix(&owner,&f,2200u).code==SPICA_ERR_INVALID);
    assert(checkpoints==1 && appended==1);
    assert(spica_ride_owner_interrupt(&owner).code==SPICA_OK);

    reset_fake();assert(start(&owner).code==SPICA_OK);
    f=good_fix();assert(spica_ride_owner_fix(&owner,&f,200u).code==SPICA_OK);
    f.valid=false;fail_checkpoint=true;
    outcome=spica_ride_owner_fix(&owner,&f,1100u);
    assert(outcome.code==SPICA_ERR_IO &&
           outcome.storage.code==SPICA_STORE_NO_SPACE &&
           owner.state==SPICA_OWNER_FAILED && checkpoints==1 &&
           appended==1 && closed==1 && published==0);

    reset_fake();spica_ride_owner_init(&owner);
    assert(!spica_ride_owner_has_full_trip_metrics(&owner));
    outcome=spica_ride_owner_continue(&owner,3,"ride.srl","ride.gpx","ride.summary",false,&rc,&gc,1000,100);
    assert(outcome.code==SPICA_ERR_INVALID && resumed==0 && owner.state==SPICA_OWNER_NEW);
    outcome=spica_ride_owner_continue(&owner,3,"ride.srl","ride.gpx","ride.summary",true,&rc,&gc,1000,100);
    assert(outcome.code==SPICA_OK && resumed==1 && began==0 && owner.state==SPICA_OWNER_ACTIVE);
    assert(!spica_ride_owner_has_full_trip_metrics(&owner));
    f=good_fix();
    outcome=spica_ride_owner_fix(&owner,&f,200);
    assert(outcome.code==SPICA_OK);
    outcome=spica_ride_owner_stop(&owner,300);
    assert(outcome.code==SPICA_OK && summary_unknown==1 && summarized==1 && published==1);
    assert(!spica_ride_owner_has_full_trip_metrics(&owner));
    reset_fake();spica_ride_owner_init(&owner);fail_resume=true;
    outcome=spica_ride_owner_continue(&owner,3,"ride.srl","ride.gpx","ride.summary",true,&rc,&gc,1000,100);
    assert(outcome.code==SPICA_ERR_IO && owner.state==SPICA_OWNER_FAILED && summarized==0);
    reset_fake();spica_ride_owner_init(&owner);
    outcome=spica_ride_owner_continue(&owner,3,"../unsafe","ride.gpx","ride.summary",true,&rc,&gc,1000,100);
    assert(outcome.code==SPICA_ERR_INVALID && resumed==0);
    assert(spica_ride_owner_metrics(NULL)==NULL);

    /* Clock-only GPS expiry and first-fix expiry must each split once.
     * At the exact freshness boundary no segment break is permitted. */
    reset_fake();assert(start(&owner).code==SPICA_OK);
    f=good_fix();assert(spica_ride_owner_fix(&owner,&f,1500).code==SPICA_OK);
    assert(spica_ride_owner_tick(&owner,4500).code==SPICA_OK && gaps==0);
    assert(spica_ride_owner_tick(&owner,4501).code==SPICA_OK);
    assert(gaps==1 && owner.recorder.codec.segment_break);
    assert(spica_ride_owner_tick(&owner,4502).code==SPICA_OK && gaps==1);
    assert(spica_ride_owner_fix(&owner,&f,5500).code==SPICA_OK);
    assert(gaps==1 && !owner.recorder.codec.segment_break);
    assert(spica_ride_owner_interrupt(&owner).code==SPICA_OK);
    reset_fake();assert(start(&owner).code==SPICA_OK);
    f=good_fix();assert(spica_ride_owner_fix(&owner,&f,1500).code==SPICA_OK);
    assert(spica_ride_owner_fix(&owner,&f,5500).code==SPICA_OK);
    assert(gaps==1 && !owner.recorder.codec.segment_break);
    assert(spica_ride_owner_fix(&owner,&f,5499).code==SPICA_ERR_INVALID);
    assert(gaps==1);
    assert(spica_ride_owner_interrupt(&owner).code==SPICA_OK);

    /* An idle GPS source must still checkpoint the dirty journal on clock
     * ticks. A clean journal must not spin on fsync, and a sync error
     * closes/faults the owner without publication or an implicit retry. */
    reset_fake();assert(start(&owner).code==SPICA_OK);
    f=good_fix();
    assert(spica_ride_owner_fix(&owner,&f,150).code==SPICA_OK);
    assert(owner.recorder.pending_checkpoint);
    assert(spica_ride_owner_tick(&owner,1099).code==SPICA_OK && checkpoints==0);
    assert(spica_ride_owner_tick(&owner,1100).code==SPICA_OK && checkpoints==1);
    assert(!owner.recorder.pending_checkpoint && owner.recorder.last_checkpoint_ms==1100);
    assert(spica_ride_owner_tick(&owner,2200).code==SPICA_OK && checkpoints==1);
    assert(spica_ride_owner_fix(&owner,&f,2250).code==SPICA_OK);
    assert(spica_ride_owner_tick(&owner,2249).code==SPICA_ERR_INVALID && checkpoints==1);
    assert(spica_ride_owner_tick(&owner,2300).code==SPICA_OK && checkpoints==2);
    assert(spica_ride_owner_fix(&owner,&f,2350).code==SPICA_OK);
    fail_checkpoint=true;
    assert(spica_ride_owner_tick(&owner,3300).code==SPICA_ERR_IO);
    assert(owner.state==SPICA_OWNER_FAILED && closed==1 &&
           published==0 && checkpoints==3);
    assert(spica_ride_owner_tick(&owner,3400).code==SPICA_ERR_INVALID &&
           checkpoints==3);
    /* Explicit interruption after a GPS/display/clock fault must flush
     * accepted but uncheckpointed records before releasing the journal.
     * It has no fresh clock, writes no GPX footer and never publishes. */
    reset_fake(); assert(start(&owner).code == SPICA_OK);
    f = good_fix();
    assert(spica_ride_owner_fix(&owner, &f, 150u).code == SPICA_OK);
    assert(owner.recorder.pending_checkpoint &&
           owner.recorder.last_checkpoint_ms == 100u);
    assert(spica_ride_owner_interrupt(&owner).code == SPICA_OK);
    assert(owner.state == SPICA_OWNER_INTERRUPTED && checkpoints == 1 &&
           closed == 1 && !owner.recorder.pending_checkpoint &&
           owner.recorder.last_checkpoint_ms == 150u &&
           owner.recorder.codec.last_monotonic_ms == 150u &&
           finished == 0 && published == 0 && summarized == 0);
    assert(spica_ride_owner_interrupt(&owner).code == SPICA_ERR_INVALID &&
           checkpoints == 1 && closed == 1);

    /* A clean journal does not need another fsync on interruption. */
    reset_fake(); assert(start(&owner).code == SPICA_OK);
    assert(!owner.recorder.pending_checkpoint);
    assert(spica_ride_owner_interrupt(&owner).code == SPICA_OK);
    assert(checkpoints == 0 && closed == 1 && finished == 0);

    /* A failed checkpoint is terminal and still closes exactly once;
     * subsequent attempts cannot claim a successful interruption. */
    reset_fake(); assert(start(&owner).code == SPICA_OK);
    f = good_fix();
    assert(spica_ride_owner_fix(&owner, &f, 150u).code == SPICA_OK);
    fail_checkpoint = true;
    outcome = spica_ride_owner_interrupt(&owner);
    assert(outcome.code == SPICA_ERR_IO &&
           outcome.storage.code == SPICA_STORE_NO_SPACE &&
           owner.state == SPICA_OWNER_FAILED &&
           checkpoints == 1 && closed == 1 &&
           finished == 0 && published == 0 && summarized == 0);
    assert(spica_ride_owner_interrupt(&owner).code == SPICA_ERR_INVALID &&
           checkpoints == 1 && closed == 1);

    /* A post-sync close error is also terminal, not an authorization
     * to retry cleanup, add a footer, or publish a recovered GPX. */
    reset_fake(); assert(start(&owner).code == SPICA_OK);
    f = good_fix();
    assert(spica_ride_owner_fix(&owner, &f, 150u).code == SPICA_OK);
    fail_close = true;
    assert(spica_ride_owner_interrupt(&owner).code == SPICA_ERR_IO);
    assert(owner.state == SPICA_OWNER_FAILED && checkpoints == 1 &&
           closed == 1 && finished == 0 && published == 0);

    puts("GPX ride owner stub-host fixture: PASS");
    return 0;
}
