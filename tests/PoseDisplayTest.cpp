#include "PoseDisplaySettings.h"
#include "GalleryLayout.h"
#include <cassert>
#include <sstream>
int main() {
    using namespace Gallery;
    const auto root=std::filesystem::path("pose-display-test-output");
    std::filesystem::create_directories(root);
    const auto pose=root/"PoseDisplay.txt",weapon=root/"WeaponDisplay.txt",outfit=root/"StudioSettings.json";
    std::error_code error;std::filesystem::remove(pose,error);
    assert(PoseDisplay::Read(pose).columns==3 && !PoseDisplay::Read(pose).portrait);
    WriteWeaponDisplaySettings({true,6},weapon);
    {std::ofstream file(outfit);file<<"outfit settings fixture";}
    for(int columns=2;columns<=6;++columns)for(bool portrait:{false,true}) {
        PoseDisplay::Settings setting{portrait,columns};PoseDisplay::Write(setting,pose);
        assert(PoseDisplay::Read(pose)==setting);
        assert(ReadWeaponDisplaySettings(weapon)==(WeaponDisplaySettings{true,6}));
        std::ifstream file(outfit);std::ostringstream content;content<<file.rdbuf();assert(content.str()=="outfit settings fixture");
        // The pose panel consumes the same gallery geometry, including portrait UV crop.
        const auto layout=MakeThumbnailLayout(900,1920,1080,setting.columns,setting.portrait);
        assert(layout.width>0 && layout.height>0 && layout.uvRight>layout.uvLeft);
        assert(ThumbnailColumns(columns,portrait)>=columns);
    }
    try{PoseDisplay::Write({false,7},pose);assert(false);}catch(const std::exception&){}
    assert(PoseDisplay::Read(pose)==(PoseDisplay::Settings{true,6}));
}
