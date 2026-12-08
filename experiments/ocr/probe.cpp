// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <dlfcn.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>
#include <stdexcept>
#include <cctype>
int main(int argc,char **argv){
    if(argc!=5){std::cerr<<"Usage: lingua-ocr-probe LIB TESSDATA LANG IMAGE.pgm\n";return 2;}
    try{
        std::ifstream f(argv[4],std::ios::binary);
        std::string magic;int w=0,h=0,max=0;
        if(!(f>>magic>>w>>h>>max)||magic!="P5"||w<1||h<1||w>6000||h>6000||1LL*w*h>24000000||max!=255)throw std::runtime_error("Expected binary PGM (P5), 8-bit grayscale");
        char sep=0;f.get(sep);
        if(!std::isspace(static_cast<unsigned char>(sep)))throw std::runtime_error("Invalid PGM header");
        std::vector<unsigned char> data(static_cast<size_t>(w)*h);
        if(!f.read(reinterpret_cast<char*>(data.data()),data.size()))throw std::runtime_error("Truncated image");
        void *lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
        if(!lib)throw std::runtime_error(dlerror());
        using Fn=int(*)(const char*,const char*,const unsigned char*,int,int,int,const char**,const char**) noexcept;
        auto run=reinterpret_cast<Fn>(dlsym(lib,"lingua_ocr_recognise"));
        if(!run)throw std::runtime_error("Missing OCR API");
        const char *text=nullptr,*err=nullptr;
        auto start=std::chrono::steady_clock::now();
        int rc=run(argv[2],argv[3],data.data(),w,h,w,&text,&err);
        if(rc){std::cerr<<(err?err:"OCR failed")<<"\n";dlclose(lib);return 1;}
        std::cout<<(text?text:"")<<"\n";
        std::cerr<<"Elapsed: "<<std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count()<<" ms\n";
        dlclose(lib);return 0;
    }catch(const std::exception &e){std::cerr<<e.what()<<"\n";return 1;}
}
