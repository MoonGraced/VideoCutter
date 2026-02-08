#pragma once
#define __STDC_CONSTANT_MACROS
#define __STDC_FORMAT_MACROS  // для PRId64, PRIu64 и т.д.
#define __STDC_LIMIT_MACROS   // для INT64_MAX, UINT64_MAX и т.д.

extern "C" {
#include <libavutil/common.h>
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libavutil/timestamp.h>
#include <libavutil/imgutils.h>
#include <libavutil/opt.h>
#include <libavutil/mathematics.h>
#include <libavutil/samplefmt.h>
}
#include <string>
#include <filesystem>

class VideoToGifAndMusicConverter
{
private:
	std::wstring path_to_file = L"";
    AVFormatContext* av_fmt_cntx_ptr = nullptr;
    AVCodecContext* dec_ctx_ptr = nullptr;
    enum AVMediaType type = AVMEDIA_TYPE_VIDEO;
    AVStream* video_stream = nullptr, * audio_stream = nullptr;
    int	stream_index, refcount = 0, video_stream_idx = -1, audio_stream_idx = -1, ret = 0, width, height, video_dst_linesize[4], video_dst_bufsize, package_number;
    enum AVPixelFormat	pix_fmt;
    bool got_frame = false;
    AVCodecContext* video_dec_ctx = nullptr, * audio_dec_ctx = nullptr;
    uint8_t* video_dst_data[4] = { nullptr };
    AVFrame* frame;
    void cleanup();
    void decode_and_encode_video_to_gif();
    std::int32_t init_video_decoder();
    std::int32_t init_audio_decoder();
    void decode_and_encode_audio_to_aac();
public:
	VideoToGifAndMusicConverter();
    ~VideoToGifAndMusicConverter();
	void set_path_to_file(const std::wstring& input_file);
	std::int32_t convert_video_to_gif_and_audio();
    int open_codec_context();
};

