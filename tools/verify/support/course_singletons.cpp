// Link SEAD singleton pointers for verify TUs that call CourseInfo::instance() / CourseData::instance().
#include <game/CourseTask.h>
#include <game_info/CourseInfo.h>
#include <map/CourseData.h>
#include <scroll/BgScrollMgr.h>

CourseInfo* CourseInfo::sInstance = nullptr;
CourseData* CourseData::sInstance = nullptr;
CourseTask* CourseTask::sInstance = nullptr;
BgScrollMgr* BgScrollMgr::sInstance = nullptr;

namespace {

struct CourseInfoVerifyBind : CourseInfo {
    static void set(CourseInfo* info) { sInstance = info; }
};

struct CourseDataVerifyBind : CourseData {
    static void set(CourseData* data) { sInstance = data; }
};

struct CourseTaskVerifyBind : CourseTask {
    static void set(CourseTask* task) { sInstance = task; }
};

struct BgScrollMgrVerifyBind : BgScrollMgr {
    static void set(BgScrollMgr* mgr) { sInstance = mgr; }
};

}  // namespace

extern "C" void verify_bind_game_singletons(void* course_info, void* course_data,
                                            void* course_task, void* scroll_mgr)
{
    CourseInfoVerifyBind::set(static_cast<CourseInfo*>(course_info));
    CourseDataVerifyBind::set(static_cast<CourseData*>(course_data));
    if (course_task)
        CourseTaskVerifyBind::set(static_cast<CourseTask*>(course_task));
    if (scroll_mgr)
        BgScrollMgrVerifyBind::set(static_cast<BgScrollMgr*>(scroll_mgr));
}