#include "PosePanelNotice.h"
#include <cassert>
int main(){
 Gallery::PosePanelNotice notice;notice.Open("Saved pose is playing.");assert(notice.guide && !notice.status);
 notice.BeginAction();notice.Observe("Changing pose...");notice.Observe("Saved pose is playing.");assert(!notice.guide);
 notice.Observe("Changing pose...");notice.Observe("Saved pose is playing.");assert(!notice.guide);
 notice.Observe("error");assert(notice.status && !notice.guide);
 notice.Open("error");assert(notice.guide && !notice.status);
 notice.BeginAction();notice.Observe("error");assert(!notice.guide && !notice.status);
}
