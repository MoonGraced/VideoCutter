#include "VideoToGifAndMusicConverter.h"

void VideoToGifAndMusicConverter::cleanup()
{
    av_freep(&this->video_dst_data[0]);
    avcodec_free_context(&this->video_dec_ctx);
    avcodec_free_context(&this->audio_dec_ctx);
    avformat_close_input(&this->av_fmt_cntx_ptr);
}

void VideoToGifAndMusicConverter::decode_and_encode_video_to_gif()
{
}

std::int32_t VideoToGifAndMusicConverter::init_video_decoder()
{
    int ret;
    AVStream* st;
    const AVCodec* dec = nullptr;
    AVDictionary* opts = nullptr;

    // 1. Найти лучший видео-поток
    ret = av_find_best_stream(this->av_fmt_cntx_ptr, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
    if (ret < 0) {
        return ret;
    }

    this->video_stream_idx = ret;
    st = this->av_fmt_cntx_ptr->streams[this->video_stream_idx];
        
    // 2. Найти декодер
    dec = avcodec_find_decoder(st->codecpar->codec_id);
    if (dec == nullptr) {
        return AVERROR_DECODER_NOT_FOUND;
    }

    // 3. Выделить контекст декодера
    this->video_dec_ctx = avcodec_alloc_context3(dec);
    if (this->video_dec_ctx == nullptr) {
        return AVERROR(ENOMEM);
    }
    
    // 4. Скопировать параметры потока в контекст
    if ((ret = avcodec_parameters_to_context(this->video_dec_ctx, st->codecpar)) < 0) {
        avcodec_free_context(&this->video_dec_ctx);
        return ret;
    }
    
    // 5. Установить опции (refcounted frames)
    if (av_dict_set(&opts, "refcounted_frames", "1", 0) < 0) {
        avcodec_free_context(&this->audio_dec_ctx);
        return AVERROR(ENOMEM);
    }
   
    // 6. Открыть декодер
    if ((ret = avcodec_open2(this->video_dec_ctx, dec, &opts)) < 0) {
        av_dict_free(&opts);
        avcodec_free_context(&this->video_dec_ctx);
        return ret;
    }

    // 7. Освободить словарь опций (данные скопированы в контекст)
    av_dict_free(&opts);

    // 8. Успешное завершение
    return 0;
}

std::int32_t VideoToGifAndMusicConverter::init_audio_decoder()
{
    int ret;
    AVStream* st;
    const AVCodec* dec = nullptr;
    AVDictionary* opts = nullptr;

    // 1. Найти лучший аудио-поток
    ret = av_find_best_stream(this->av_fmt_cntx_ptr, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);
    if (ret < 0) {
        return ret;
    }

    this->audio_stream_idx = ret;
    st = this->av_fmt_cntx_ptr->streams[this->audio_stream_idx];

    // 2. Найти декодер
    dec = avcodec_find_decoder(st->codecpar->codec_id);
    if (dec == nullptr) {
        return AVERROR_DECODER_NOT_FOUND;
    }

    // 3. Выделить контекст декодера
    this->audio_dec_ctx = avcodec_alloc_context3(dec);
    if (this->audio_dec_ctx == nullptr) {
        return AVERROR(ENOMEM);
    }

    // 4. Скопировать параметры потока в контекст
    if ((ret = avcodec_parameters_to_context(this->audio_dec_ctx, st->codecpar)) < 0) {
        avcodec_free_context(&this->audio_dec_ctx);
        return ret;
    }

    // 5. Установить опции (refcounted frames)
    if (av_dict_set(&opts, "refcounted_frames", "1", 0) < 0) {
        avcodec_free_context(&this->audio_dec_ctx);
        return AVERROR(ENOMEM);
    }

    // 6. Открыть декодер
    if ((ret = avcodec_open2(this->audio_dec_ctx, dec, &opts)) < 0) {
        av_dict_free(&opts);
        avcodec_free_context(&this->audio_dec_ctx);
        return ret;
    }

    // 7. Освободить словарь опций (данные скопированы в контекст)
    av_dict_free(&opts);

    // 8. Успешное завершение
    return 0;
}

VideoToGifAndMusicConverter::VideoToGifAndMusicConverter()
{
}

VideoToGifAndMusicConverter::~VideoToGifAndMusicConverter()
{
    this->cleanup();
}

void VideoToGifAndMusicConverter::set_path_to_file(const std::wstring& input_file)
{
	this->path_to_file = input_file;
}

std::int32_t VideoToGifAndMusicConverter::convert_video_to_gif_and_audio()
{
	if (this->path_to_file == L"") {
		return -1;
	}
    std::filesystem::path path(this->path_to_file);
    std::string utf8_path{ path.u8string().begin(), path.u8string().end() };
	if (avformat_open_input(&this->av_fmt_cntx_ptr, utf8_path.c_str(), nullptr, nullptr) < 0) {
		return -2;
	}
    /* retrieve stream information */
    if (avformat_find_stream_info(this->av_fmt_cntx_ptr, nullptr) < 0) {
        return -3;
    }

    if (this->init_video_decoder() != 0) {
        return -4;
    }

    if (this->init_audio_decoder() != 0) {
        return -5;
    }
    if (this->open_codec_context() >= 0) {
        this->video_stream = this->av_fmt_cntx_ptr->streams[this->video_stream_idx];
        this->audio_stream = this->av_fmt_cntx_ptr->streams[this->audio_stream_idx];
        /* allocate image where the decoded image will be put */
        this->width = this->video_dec_ctx->width;
        this->height = this->video_dec_ctx->height;
        this->pix_fmt = this->video_dec_ctx->pix_fmt;
        this->ret = av_image_alloc(this->video_dst_data, this->video_dst_linesize,
            this->width, this->height, this->pix_fmt, 1);
        if (this->ret < 0) {
            return -4;
        }
        this->video_dst_bufsize = this->ret;
    }
	return 0;
}

int VideoToGifAndMusicConverter::open_codec_context() {
    int ret;
    AVStream* st;
    const AVCodec* dec = nullptr;
    AVDictionary* opts = nullptr;
    ret = av_find_best_stream(this->av_fmt_cntx_ptr, type, -1, -1, nullptr, 0);
    if (ret == AVERROR_DECODER_NOT_FOUND || ret == AVERROR_STREAM_NOT_FOUND) {
        return ret;
    }
    else {
        this->video_stream_idx = ret;
        st = this->av_fmt_cntx_ptr->streams[this->video_stream_idx];
        /* find decoder for the stream */
        dec = avcodec_find_decoder(st->codecpar->codec_id);
        if (dec == nullptr) {
            return AVERROR(EINVAL);
        }
        /* Allocate a codec context for the decoder */
        this->video_dec_ctx = avcodec_alloc_context3(dec);
        if (this->video_dec_ctx == nullptr) {
            return AVERROR(ENOMEM);
        }
        /* Copy codec parameters from input stream to output codec context */
        if ((ret = avcodec_parameters_to_context(this->video_dec_ctx, st->codecpar)) < 0) {
            avcodec_free_context(&this->video_dec_ctx);
            return ret;
        }
        /* Init the decoders, with or without reference counting */
        av_dict_set(&opts, "refcounted_frames", this->refcount ? "1" : "0", 0);
        if ((ret = avcodec_open2(this->video_dec_ctx, dec, &opts)) < 0) {
            return ret;
        }
    }
    return 0;
}