/* Reuse the real display translation unit and its native service fixtures.
 * The status implementation is not copied or replaced by a test double. */
#define main pc114_display_fixture_main
#include "test_display.c"
#undef main
#include <pthread.h>

static uint64_t photo_word(void){return __atomic_load_n(&pc92_photo,__ATOMIC_ACQUIRE);}
static void expect_photo(int32_t angle,unsigned status){
 assert(photo_word()==((uint64_t)(uint32_t)angle<<32|status));
 assert(iq4_pc_photo_pitch_92()==angle&&iq4_pc_photo_status_91()==status);
}
static void ordered_destinations(void){
 expect_photo(INT32_MIN,PC91_NONE);
 const uint64_t first=iq4_pc_photo_admit_114();
 const uint64_t second=iq4_pc_photo_admit_114();
 assert(first&&second==first+1);
 expect_photo(INT32_MIN,PC91_NONE); /* Admission is not a render begin. */
 iq4_pc_photo_report_114(first,PC91_SAVED);
 iq4_pc_photo_begin_114(0,3,1);
 iq4_pc_photo_begin_114(second+1,3,1); /* Never admitted. */
 expect_photo(INT32_MIN,PC91_NONE);
 iq4_pc_photo_begin_114(first,-12.3f,1);
 iq4_pc_photo_report_114(first,PC91_WORKING);
 expect_photo(-123,PC91_WORKING);
 iq4_pc_photo_begin_114(first,9,0); /* Same photograph, second destination. */
 expect_photo(-123,PC91_WORKING);
 iq4_pc_photo_report_114(first,PC91_SAVED);
 iq4_pc_photo_begin_114(first,9,1);
 iq4_pc_photo_report_114(first,PC91_WORKING);
 iq4_pc_photo_report_114(first,PC91_NONE);
 expect_photo(-123,PC91_SAVED);
 iq4_pc_photo_report_114(first,PC91_SAVE_FAILED);
 iq4_pc_photo_report_114(first,PC91_SAVED);
 iq4_pc_photo_report_114(first,PC91_MEMORY);
 expect_photo(-123,PC91_SAVE_FAILED); /* First failure survives late success. */
 iq4_pc_photo_begin_114(second,4.5f,1);
 expect_photo(45,PC91_NONE);
 iq4_pc_photo_report_114(second,PC91_MEMORY);
 iq4_pc_photo_begin_114(first,8,1);
 iq4_pc_photo_report_114(first,PC91_SAVE_FAILED);
 iq4_pc_photo_begin_114(second,8,1);
 iq4_pc_photo_report_114(second,PC91_SAVED);
 iq4_pc_photo_report_114(second,UINT32_MAX);
 iq4_pc_photo_report_114(0,PC91_SOURCE);
 expect_photo(45,PC91_MEMORY);
 /* A later-admitted photograph starts first; old queued work cannot win. */
 const uint64_t queued=iq4_pc_photo_admit_114(),newer=iq4_pc_photo_admit_114();
 iq4_pc_photo_begin_114(newer,6,1);
 iq4_pc_photo_report_114(newer,PC91_SAVED);
 iq4_pc_photo_begin_114(queued,7,1);
 iq4_pc_photo_report_114(queued,PC91_SOURCE);
 expect_photo(60,PC91_SAVED);
}
static void terminal_precedence(void){
 const unsigned successes[]={PC91_SAVED,PC92_LEVEL_SAVED,PC92_DISABLED,PC104_UNCORRECTED_SAVED};
 const unsigned failures[]={PC91_METADATA,PC91_LENS,PC91_RANGE,PC91_SOURCE,
  PC91_MEMORY,PC91_CANCELLED,PC91_SAVE_FAILED,PC92_NO_CAPTURE};
 for(unsigned i=0;i<sizeof successes/sizeof *successes;++i)
 for(unsigned j=0;j<sizeof failures/sizeof *failures;++j)
 for(unsigned fail_first=0;fail_first<2;++fail_first){
  const uint64_t token=iq4_pc_photo_admit_114();
  iq4_pc_photo_begin_114(token,-1,1);
  iq4_pc_photo_report_114(token,fail_first?failures[j]:successes[i]);
  iq4_pc_photo_begin_114(token,99,0);
  iq4_pc_photo_report_114(token,fail_first?successes[i]:failures[j]);
  iq4_pc_photo_report_114(token,PC91_WORKING);
  expect_photo(-10,failures[j]);
 }
}
static void invalid_angles_and_legacy(void){
 const float invalid[]={__builtin_nanf(""),__builtin_inff(),-__builtin_inff(),-90.1f,90.1f};
 for(unsigned i=0;i<sizeof invalid/sizeof *invalid;++i){
  uint64_t token=iq4_pc_photo_admit_114();iq4_pc_photo_begin_114(token,invalid[i],1);
  iq4_pc_photo_report_114(token,PC91_METADATA);expect_photo(INT32_MIN,PC91_METADATA);
 }
 uint64_t token=iq4_pc_photo_admit_114();iq4_pc_photo_begin_114(token,12,0);
 expect_photo(INT32_MIN,PC91_NONE);
 token=iq4_pc_photo_admit_114();iq4_pc_photo_begin_114(token,-90,1);expect_photo(-900,PC91_NONE);
 token=iq4_pc_photo_admit_114();iq4_pc_photo_begin_114(token,90,1);expect_photo(900,PC91_NONE);
 iq4_pc_photo_start_92(8.7f,1);iq4_pc_photo_report_91(PC91_SAVED);expect_photo(87,PC91_SAVED);
 token=iq4_pc_photo_admit_114();iq4_pc_photo_begin_114(token,0,1);
 iq4_pc_photo_report_91(PC91_SAVE_FAILED);expect_photo(0,PC91_NONE);
 iq4_pc_photo_report_114(token,PC92_LEVEL_SAVED);expect_photo(0,PC92_LEVEL_SAVED);
 iq4_pc_photo_start_92(0,0);expect_photo(INT32_MIN,PC91_NONE);
}
enum {Threads=4,Tokens=400};
static unsigned go;
static uint64_t issued[Threads][Tokens];
static void check_concurrent_word(void){
 const uint64_t word=photo_word();const unsigned status=(unsigned)word;
 if(status==PC91_SAVED)assert((int32_t)(word>>32)==100);
 else if(status==PC91_MEMORY)assert((int32_t)(word>>32)==200);
 else assert(status==PC91_NONE||status==PC91_WORKING);
}
static void *concurrent_writer(void *arg){
 const uintptr_t index=(uintptr_t)arg;
 while(!__atomic_load_n(&go,__ATOMIC_ACQUIRE)){}
 for(unsigned i=0;i<Tokens;++i){
  const uint64_t token=iq4_pc_photo_admit_114();issued[index][i]=token;
  iq4_pc_photo_begin_114(token,token&1?10:20,1);
  iq4_pc_photo_report_114(token,PC91_WORKING);
  iq4_pc_photo_report_114(token,token&1?PC91_SAVED:PC91_MEMORY);
  check_concurrent_word();
 }
 return 0;
}
static void concurrent_order(void){
 pthread_t writers[Threads];const uint64_t before=pc114_sequence;
 unsigned seen[Threads*Tokens]={0};
 for(uintptr_t i=0;i<Threads;++i)assert(!pthread_create(&writers[i],0,concurrent_writer,(void*)i));
 __atomic_store_n(&go,1,__ATOMIC_RELEASE);
 for(unsigned i=0;i<Threads;++i)assert(!pthread_join(writers[i],0));
 for(unsigned i=0;i<Threads;++i)for(unsigned j=0;j<Tokens;++j){
  const uint64_t offset=issued[i][j]-before-1;assert(offset<Threads*Tokens&&!seen[offset]);seen[offset]=1;
 }
 assert(pc114_current==before+Threads*Tokens&&pc114_sequence==pc114_current);
 expect_photo(pc114_current&1?100:200,pc114_current&1?PC91_SAVED:PC91_MEMORY);
}
static void exhausted_sequence(void){
 /* Reach the finite boundary without manufacturing 2^64 real captures. */
 const uint64_t before=photo_word();pc114_sequence=UINT64_MAX;
 assert(!iq4_pc_photo_admit_114());
 iq4_pc_photo_begin_114(0,4,1);iq4_pc_photo_report_114(0,PC91_SAVED);
 assert(photo_word()==before);
}
int main(void){
 ordered_destinations();terminal_precedence();invalid_angles_and_legacy();
 concurrent_order();exhausted_sequence();
 puts("PASS photograph status: ordered shared tokens, late card/IQP results, first failure precedence, immutable angle, invalid metadata, coherent atomic word, legacy isolation, concurrent admission and exhaustion");
 return 0;
}
