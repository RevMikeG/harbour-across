// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <dlfcn.h>
#include <iostream>
#include <chrono>
#include <sys/resource.h>
int main(int argc,char** argv){
    if(argc!=2&&argc!=6){std::cerr<<"Usage: probe LIB [MODEL FROM TO TEXT]\n";return 2;}
    void* lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
    if(!lib){std::cerr<<dlerror()<<"\n";return 1;}
    using Version=const char*(*)();
    using Translate=int(*)(const char*,const char*,const char*,const char*,const char**,const char**);
    using Reset=void(*)();
    auto version=reinterpret_cast<Version>(dlsym(lib,"lingua_ct2_version"));
    auto translate=reinterpret_cast<Translate>(dlsym(lib,"lingua_ct2_translate"));
    auto reset=reinterpret_cast<Reset>(dlsym(lib,"lingua_ct2_reset"));
    if(!version||!translate||!reset){std::cerr<<"Missing engine ABI\n";return 1;}
    std::cout<<version()<<"\n";
    if(argc==2)return 0;
    auto start=std::chrono::steady_clock::now();
    const char *out=nullptr,*err=nullptr;
    int rc=translate(argv[2],argv[3],argv[4],argv[5],&out,&err);
    if(rc)std::cerr<<(err?err:"Error")<<"\n";
    else std::cout<<(out?out:"")<<"\n";
    auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
    struct rusage usage{};
    getrusage(RUSAGE_SELF,&usage);
    std::cout<<"Elapsed ms (including model load): "<<ms<<"\nPeak RSS KiB: "<<usage.ru_maxrss<<"\n";
    reset();return rc;
}
