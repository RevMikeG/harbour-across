#include <ctranslate2/translator.h>
#include <sentencepiece_processor.h>
#include <memory>
#include <string>
#include <vector>
#include <stdexcept>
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
        if(src==trg||src.empty()||trg.empty()||input.empty()||input.size()>4096)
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
        if(tokens.size()>256)throw std::runtime_error("Experimental input exceeds 256 tokens");
        const std::string sourceTag="__"+src+"__",targetTag="__"+trg+"__";
        tokens.insert(tokens.begin(),sourceTag);tokens.push_back("</s>");
        ctranslate2::TranslationOptions opts;
        opts.beam_size=1;opts.max_decoding_length=256;
        auto translations=translator->translate_batch({tokens},{{targetTag}},opts);
        if(translations.empty()||translations.front().hypotheses.empty())throw std::runtime_error("No result");
        auto pieces=translations.front().hypotheses.front();
        if(!pieces.empty()&&pieces.front()==targetTag)pieces.erase(pieces.begin());
        if(!pieces.empty()&&pieces.back()=="</s>")pieces.pop_back();
        status=tokenizer->Decode(pieces,&result);
        if(!status.ok()||result.empty())throw std::runtime_error("Decoding failed");
        *out=result.c_str();return 0;
    }catch(const std::exception &e){error=e.what();}catch(...){error="Unknown CT2 failure";}
    reset();*err=error.c_str();return 1;
}
