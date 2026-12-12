#include "PoseReferenceData.h"
#include <cassert>
using namespace Gallery::PosePresets;
int main() {
    const auto original=Normalize("Animations\\male\\MT_Idle.HKX");
    assert(original=="male/mt_idle.hkx");
    assert(ClassifyReference(original,original,true)==ReferenceStatus::Original);
    const auto path=Normalize("Actors\\Character\\Animations\\DynamicAnimationReplacer\\_CustomConditions\\4110\\female\\mt_idle.hkx");
    assert(ClassifyReference(original,path,true)==ReferenceStatus::Replacement);
    assert(ClassifyReference(original,path,false)==ReferenceStatus::Unloaded);
    assert(ClassifyReference(original,"",true)==ReferenceStatus::InvalidPath);
    assert(ClassifyReference(original,"mt_idle.hkx",true)==ReferenceStatus::InvalidPath);
    assert(ClassifyReference(original,"../male/mt_idle.hkx",true)==ReferenceStatus::InvalidPath);
    assert(ClassifyReference(original,"C:/outside/pose.hkx",true)==ReferenceStatus::InvalidPath);
    assert(ClassifyReference(original,"female/mt_idle.nif",true)==ReferenceStatus::InvalidPath);
    const auto variant=Normalize("meshes/actors/character/animations/OpenAnimationReplacer/Example/Set/_variants/01.hkx");
    assert(ClassifyReference(original,variant,true)==ReferenceStatus::Replacement);
    // A discovered replacement is not converted into a replayable FNIS entry.
    const auto entry=ParseBasic("b IdlePose idle.hkx","poses","poses/FNIS_Poses_List.txt");
    assert(entry && !Match({*entry},path));
    assert(Decode(Encode({*entry}))[0]==*entry); // old save format is unchanged
}
