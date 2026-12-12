#pragma once
#include <string>
namespace Gallery {
class PosePanelNotice {
 std::string message;
public:
 bool guide=true,status=false;
 void Open(const std::string& current){guide=true;status=false;message=current;}
 void BeginAction(){guide=false;status=false;}
 void Observe(const std::string& current){if(current!=message){message=current;status=true;}}
};
}
