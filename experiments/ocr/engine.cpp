#include <tesseract/baseapi.h>
#include <memory>
#include <string>
#include <stdexcept>
namespace { thread_local std::string output,error; }
extern "C" __attribute__((visibility("default"))) const char *lingua_ocr_version() noexcept {return "lingua-ocr ABI 1";}
extern "C" __attribute__((visibility("default"))) int lingua_ocr_recognise(const char *directory,const char *language,const unsigned char *pixels,int width,int height,int stride,const char **text,const char **err) noexcept {
    *text=nullptr;*err=nullptr;
    try {
        if(!directory||!language||!pixels||width<1||height<1||width>6000||height>6000||stride<width||static_cast<long long>(width)*height>24000000)throw std::runtime_error("Invalid grayscale image");
        tesseract::TessBaseAPI api;
        if(api.Init(directory,language,tesseract::OEM_LSTM_ONLY)!=0)throw std::runtime_error("Could not load recognition language");
        api.SetPageSegMode(tesseract::PSM_AUTO);
        api.SetImage(pixels,width,height,1,stride);
        api.SetSourceResolution(300);
        std::unique_ptr<char[]> result(api.GetUTF8Text());
        if(!result)throw std::runtime_error("Recognition failed");
        output=result.get();*text=output.c_str();return 0;
    }catch(const std::exception &e){error=e.what();}catch(...){error="Unknown OCR failure";}
    *err=error.c_str();return 1;
}
