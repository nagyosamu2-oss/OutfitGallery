#include "SmoothCamHandshake.h"
#include <iostream>
#include <stdexcept>
using Gallery::SmoothCamHandshake;
void check(bool ok) { if(!ok) throw std::runtime_error("SmoothCam recovery regression"); }
int main() {
    SmoothCamHandshake h; bool ready=false, registration=true, delivery=true, reply=false;
    unsigned registrations=0, requests=0, reports=0;
    auto reg=[&]{++registrations;return registration;};
    auto req=[&]{++requests;if(reply)ready=true;return delivery;};
    auto isReady=[&]{return ready;};
    auto report=[&](unsigned,bool,bool,bool){++reports;};
    auto ensure=[&](bool present,std::uint64_t now){return h.Ensure(present,now,reg,req,isReady,report);};
    check(!ensure(false,0) && registrations==0 && requests==0);
    check(h.RegisterOnce(reg)); // PostLoad, but PostPostLoad never arrives.
    reply=true; check(ensure(true,5000) && registrations==1 && requests==1 && reports==1);
    check(ensure(true,5001) && requests==1); // Ready never re-requests.
    h={};ready=false;reply=false;registrations=requests=reports=0;
    check(!ensure(true,0)); // Standard request delivered, no callback.
    reply=true;check(!ensure(true,999) && requests==1);
    check(ensure(true,1000) && requests==2 && registrations==1);
    h={};ready=false;registration=false;registrations=requests=0;
    check(!ensure(true,2000) && requests==0);
    registration=true;check(ensure(true,3000) && registrations==2 && requests==1);
    h={};ready=false;reply=false;delivery=false;registrations=requests=0;
    check(!ensure(true,4000));delivery=true;reply=true;
    check(ensure(true,5000) && requests==2 && registrations==1);
    h={};ready=false;reply=true;delivery=false;
    check(ensure(true,6000)); // Callback is authoritative, not dispatch bool.
    std::cout<<"PASS: absent module, missed startup, synchronous callback, ready reuse, throttle, listener and dispatch recovery\n";
}
