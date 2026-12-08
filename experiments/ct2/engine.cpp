// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <ctranslate2/translator.h>
#include <sentencepiece_processor.h>
#include <memory>
#include <string>
#include <vector>
#include <stdexcept>
#include <algorithm>
namespace {
std::unique_ptr<ctranslate2::Translator> translator;
std::unique_ptr<sentencepiece::SentencePieceProcessor> tokenizer;
std::string loaded, result, error;
void reset(){translator.reset();tokenizer.reset();loaded.clear();}
}
extern "C" __attribute__((visibility("default"))) const char* lingua_ct2_version() noexcept {return "lingua-ct2 ABI 1";}
extern "C" __attribute__((visibility("default"))) void lingua_ct2_reset() noexcept {reset();}
extern "C" __attribute__((visibility("default"))) int lingua_ct2_translate(
    const char* model,const char* from,const char* to,const char* text,const char** out,const char** err) noexcept {
    *out=nullptr;*err=nullptr;
    try {
        if(!model||!from||!to||!text)throw std::runtime_error("Missing argument");
        const std::string path(model),src(from),trg(to),input(text);
        if(src==trg||src.empty()||trg.empty()||input.empty()||input.size()>40000)
            throw std::runtime_error("Invalid direct translation request");
        if(!translator||loaded!=path){
            reset();
            auto sp=std::make_unique<sentencepiece::SentencePieceProcessor>();
            auto status=sp->Load(path+"/tokenizer/sentencepiece.bpe.model");
            if(!status.ok())throw std::runtime_error(status.ToString());
            auto engine=std::make_unique<ctranslate2::Translator>(path,ctranslate2::Device::CPU,ctranslate2::ComputeType::INT8);
            tokenizer=std::move(sp);translator=std::move(engine);loaded=path;
        }
        std::vector<std::string> tokens;
        auto status=tokenizer->Encode(input,&tokens);
        if(!status.ok())throw std::runtime_error(status.ToString());
        const std::string sourceTag="__"+src+"__",targetTag="__"+trg+"__";
        ctranslate2::TranslationOptions opts;
        opts.beam_size=1;opts.max_decoding_length=384;
        result.clear();
        for(size_t offset=0;offset<tokens.size();){
            size_t end=std::min(offset+192,tokens.size());
            if(end<tokens.size()){
                // Prefer a SentencePiece word boundary; never drop a token.
                size_t candidate=end;
                while(candidate>offset+128&&tokens[candidate].compare(0,3,"▁")!=0)--candidate;
                if(candidate>offset+128)end=candidate;
            }
            std::vector<std::string> chunk(tokens.begin()+offset,tokens.begin()+end);
            chunk.insert(chunk.begin(),sourceTag);chunk.push_back("</s>");
            auto translations=translator->translate_batch({chunk},{{targetTag}},opts);
            if(translations.empty()||translations.front().hypotheses.empty())throw std::runtime_error("No result");
            auto pieces=translations.front().hypotheses.front();
            if(!pieces.empty()&&pieces.front()==targetTag)pieces.erase(pieces.begin());
            if(!pieces.empty()&&pieces.back()=="</s>")pieces.pop_back();
            if(pieces.size()>=383)throw std::runtime_error("Output reached decoding limit; please shorten the sentence");
            std::string decoded;
            status=tokenizer->Decode(pieces,&decoded);
            if(!status.ok()||decoded.empty())throw std::runtime_error("Decoding failed");
            if(!result.empty())result+=" ";
            result+=decoded;offset=end;
        }
        if(result.empty())throw std::runtime_error("Empty translation");
        *out=result.c_str();return 0;
    }catch(const std::exception &e){error=e.what();}catch(...){error="Unknown CT2 failure";}
    reset();*err=error.c_str();return 1;
}
