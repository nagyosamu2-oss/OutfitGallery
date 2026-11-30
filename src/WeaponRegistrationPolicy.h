#pragma once
namespace Gallery {
constexpr unsigned kSaveWeaponSet=44,kApplyWeaponSet=45,kSaveWeaponVoiceSet=46;
constexpr bool IsWeaponRegistration(unsigned command){return command==kSaveWeaponSet || command==kSaveWeaponVoiceSet;}
constexpr bool IncludesRegisteredVoice(unsigned command){return command==kSaveWeaponVoiceSet;}
}
