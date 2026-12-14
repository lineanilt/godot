// SPDX-License-Identifier: MPL-2.0

#include "video_stream_ffmpeg.h"

#include "core/os/memory.h"
#include "core/print_string.h"

#include <string.h>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
#include <libavutil/channel_layout.h>
#include <libavutil/imgutils.h>
#include <libavutil/opt.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
#ifdef FFMPEG_ENABLE_LIBASS
#include <ass/ass.h>
#endif
}

#ifdef FFMPEG_ENABLE_LIBASS
static void _ass_msg_cb(int p_level, const char *p_fmt, va_list p_args, void *p_data) {
}
#endif

int VideoStreamPlaybackFFmpeg::_avio_read_packet(void *p_opaque, uint8_t *p_buf, int p_buf_size) {
	FileAccess *f = static_cast<FileAccess *>(p_opaque);
	if (!f || p_buf_size <= 0) {
		return AVERROR_EOF;
	}

	uint64_t bytes_read = f->get_buffer(p_buf, (uint64_t)p_buf_size);
	if (bytes_read == 0) {
		return AVERROR_EOF;
	}
	return (int)bytes_read;
}

int64_t VideoStreamPlaybackFFmpeg::_avio_seek(void *p_opaque, int64_t p_offset, int p_whence) {
	FileAccess *f = static_cast<FileAccess *>(p_opaque);
	if (!f) {
		return -1;
	}

	int64_t file_len = (int64_t)f->get_len();
	if (p_whence == AVSEEK_SIZE) {
		return file_len;
	}

	int whence = p_whence & ~AVSEEK_FORCE;
	int64_t target = 0;

	switch (whence) {
		case SEEK_SET:
			target = p_offset;
			break;
		case SEEK_CUR:
			target = (int64_t)f->get_position() + p_offset;
			break;
		case SEEK_END:
			target = file_len + p_offset;
			break;
		default:
			return -1;
	}

	if (target < 0) {
		target = 0;
	} else if (target > file_len) {
		target = file_len;
	}

	f->seek((uint64_t)target);
	return (int64_t)f->get_position();
}

Error VideoStreamPlaybackFFmpeg::_open() {
	_close();

	if (file_path.empty()) {
		return ERR_INVALID_PARAMETER;
	}

	Error err = OK;
	file = FileAccess::open(file_path, FileAccess::READ, &err);
	if (!file) {
		return err != OK ? err : ERR_CANT_OPEN;
	}

	avio_buffer = (uint8_t *)av_malloc(AVIO_BUFFER_SIZE);
	if (!avio_buffer) {
		_close();
		return ERR_OUT_OF_MEMORY;
	}

	avio_ctx = avio_alloc_context(avio_buffer, AVIO_BUFFER_SIZE, 0, file, _avio_read_packet, nullptr, _avio_seek);
	if (!avio_ctx) {
		_close();
		return ERR_OUT_OF_MEMORY;
	}

	format_ctx = avformat_alloc_context();
	if (!format_ctx) {
		_close();
		return ERR_OUT_OF_MEMORY;
	}

	format_ctx->pb = avio_ctx;
	format_ctx->flags |= AVFMT_FLAG_CUSTOM_IO;

	if (avformat_open_input(&format_ctx, nullptr, nullptr, nullptr) < 0) {
		_close();
		return ERR_CANT_OPEN;
	}

	if (avformat_find_stream_info(format_ctx, nullptr) < 0) {
		_close();
		return ERR_CANT_OPEN;
	}

	video_stream_idx = av_find_best_stream(format_ctx, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
	if (video_stream_idx < 0) {
		_close();
		return ERR_CANT_OPEN;
	}

	AVStream *v_stream = format_ctx->streams[video_stream_idx];
	const AVCodec *v_codec = avcodec_find_decoder(v_stream->codecpar->codec_id);
	if (!v_codec) {
		_close();
		return ERR_UNAVAILABLE;
	}

	video_codec_ctx = avcodec_alloc_context3(v_codec);
	if (!video_codec_ctx) {
		_close();
		return ERR_OUT_OF_MEMORY;
	}

	if (avcodec_parameters_to_context(video_codec_ctx, v_stream->codecpar) < 0) {
		_close();
		return ERR_CANT_OPEN;
	}

	video_codec_ctx->thread_count = 0;

	if (avcodec_open2(video_codec_ctx, v_codec, nullptr) < 0) {
		_close();
		return ERR_CANT_OPEN;
	}

	width = video_codec_ctx->width;
	height = video_codec_ctx->height;
	if (width <= 0 || height <= 0) {
		_close();
		return ERR_CANT_OPEN;
	}

	video_time_base = av_q2d(v_stream->time_base);
	if (v_stream->avg_frame_rate.num > 0 && v_stream->avg_frame_rate.den > 0) {
		frame_duration = 1.0 / av_q2d(v_stream->avg_frame_rate);
	} else if (v_stream->r_frame_rate.num > 0 && v_stream->r_frame_rate.den > 0) {
		frame_duration = 1.0 / av_q2d(v_stream->r_frame_rate);
	} else {
		frame_duration = 1.0 / 30.0;
	}

	if (v_stream->duration != AV_NOPTS_VALUE && video_time_base > 0.0) {
		length_sec = v_stream->duration * video_time_base;
	} else if (format_ctx->duration != AV_NOPTS_VALUE) {
		length_sec = (double)format_ctx->duration / (double)AV_TIME_BASE;
	} else {
		length_sec = 0.0;
	}

	video_frame = av_frame_alloc();
	packet = av_packet_alloc();
	if (!video_frame || !packet) {
		_close();
		return ERR_OUT_OF_MEMORY;
	}

	sws_ctx = sws_getContext(
			width,
			height,
			video_codec_ctx->pix_fmt,
			width,
			height,
			AV_PIX_FMT_RGBA,
			SWS_BILINEAR,
			nullptr,
			nullptr,
			nullptr);
	if (!sws_ctx) {
		_close();
		return ERR_CANT_CREATE;
	}

	frame_data.resize(width * height * 4);
	if (texture.is_null()) {
		texture.instance();
	}
	texture->create(width, height, Image::FORMAT_RGBA8, Texture::FLAG_FILTER | Texture::FLAG_VIDEO_SURFACE);

	_open_audio_stream(requested_audio_track);
	_open_subtitle_stream(requested_subtitle_track);

	playback_time = 0.0;
	current_frame_pts = 0.0;
	eof_reached = false;
	has_video_frame = false;
	frame_dirty = false;

	if (_decode_step()) {
		_upload_texture();
	}

	return OK;
}

void VideoStreamPlaybackFFmpeg::_close() {
	_close_subtitle_stream();
	_close_audio_stream();

	if (sws_ctx) {
		sws_freeContext(sws_ctx);
		sws_ctx = nullptr;
	}

	if (video_frame) {
		av_frame_free(&video_frame);
	}

	if (video_codec_ctx) {
		avcodec_free_context(&video_codec_ctx);
	}

	if (packet) {
		av_packet_free(&packet);
	}

	if (format_ctx) {
		avformat_close_input(&format_ctx);
	}

	if (avio_ctx) {
		av_freep(&avio_ctx->buffer);
		avio_context_free(&avio_ctx);
		avio_buffer = nullptr;
	} else if (avio_buffer) {
		av_freep(&avio_buffer);
	}

	if (file) {
		file->close();
		memdelete(file);
		file = nullptr;
	}

	video_stream_idx = -1;
	width = 0;
	height = 0;
	length_sec = 0.0;
	playback_time = 0.0;
	current_frame_pts = 0.0;
	video_time_base = 0.0;
	eof_reached = false;
	has_video_frame = false;
	frame_dirty = false;
}

bool VideoStreamPlaybackFFmpeg::_open_audio_stream(int p_track_idx) {
	_close_audio_stream();

	if (!format_ctx || p_track_idx < 0) {
		return false;
	}

	int found_audio = -1;
	int audio_counter = 0;
	for (unsigned int i = 0; i < format_ctx->nb_streams; i++) {
		if (format_ctx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) {
			if (audio_counter == p_track_idx) {
				found_audio = (int)i;
				break;
			}
			audio_counter++;
		}
	}

	if (found_audio < 0) {
		return false;
	}

	AVStream *a_stream = format_ctx->streams[found_audio];
	const AVCodec *a_codec = avcodec_find_decoder(a_stream->codecpar->codec_id);
	if (!a_codec) {
		return false;
	}

	audio_codec_ctx = avcodec_alloc_context3(a_codec);
	if (!audio_codec_ctx) {
		return false;
	}

	if (avcodec_parameters_to_context(audio_codec_ctx, a_stream->codecpar) < 0) {
		_close_audio_stream();
		return false;
	}

	if (avcodec_open2(audio_codec_ctx, a_codec, nullptr) < 0) {
		_close_audio_stream();
		return false;
	}

	int in_rate = audio_codec_ctx->sample_rate > 0 ? audio_codec_ctx->sample_rate : AUDIO_MIX_RATE;
	audio_sample_rate = AUDIO_MIX_RATE;
	audio_channels = 2;

#if LIBAVUTIL_VERSION_INT >= AV_VERSION_INT(57, 28, 100)
	int in_ch = audio_codec_ctx->ch_layout.nb_channels;

	AVChannelLayout out_layout = {};
	AVChannelLayout in_layout = {};
	av_channel_layout_default(&out_layout, audio_channels);
	av_channel_layout_copy(&in_layout, &audio_codec_ctx->ch_layout);
	if (in_layout.order == AV_CHANNEL_ORDER_UNSPEC) {
		av_channel_layout_default(&in_layout, in_ch > 0 ? in_ch : audio_channels);
	}

	int swr_err = swr_alloc_set_opts2(
			&swr_ctx,
			&out_layout,
			AV_SAMPLE_FMT_FLT,
			audio_sample_rate,
			&in_layout,
			audio_codec_ctx->sample_fmt,
			in_rate,
			0,
			nullptr);

	av_channel_layout_uninit(&out_layout);
	av_channel_layout_uninit(&in_layout);

	if (swr_err < 0 || !swr_ctx) {
		_close_audio_stream();
		return false;
	}
#else
	int in_ch = audio_codec_ctx->channels;

	uint64_t in_ch_layout = audio_codec_ctx->channel_layout;
	if (in_ch_layout == 0) {
		in_ch_layout = (uint64_t)av_get_default_channel_layout(in_ch > 0 ? in_ch : audio_channels);
	}
	uint64_t out_ch_layout = AV_CH_LAYOUT_STEREO;

	swr_ctx = swr_alloc_set_opts(
			nullptr,
			(int64_t)out_ch_layout,
			AV_SAMPLE_FMT_FLT,
			audio_sample_rate,
			(int64_t)in_ch_layout,
			audio_codec_ctx->sample_fmt,
			in_rate,
			0,
			nullptr);

	if (!swr_ctx) {
		_close_audio_stream();
		return false;
	}
#endif

	if (swr_init(swr_ctx) < 0) {
		_close_audio_stream();
		return false;
	}

	audio_frame = av_frame_alloc();
	if (!audio_frame) {
		_close_audio_stream();
		return false;
	}

	audio_stream_idx = found_audio;
	audio_time_base = av_q2d(a_stream->time_base);
	return true;
}

void VideoStreamPlaybackFFmpeg::_close_audio_stream() {
	if (swr_ctx) {
		swr_free(&swr_ctx);
	}

	if (audio_frame) {
		av_frame_free(&audio_frame);
	}

	if (audio_codec_ctx) {
		avcodec_free_context(&audio_codec_ctx);
	}

	if (audio_resample_buffer) {
		memfree(audio_resample_buffer);
		audio_resample_buffer = nullptr;
	}
	audio_resample_capacity = 0;

	audio_stream_idx = -1;
	audio_channels = 0;
	audio_sample_rate = AUDIO_MIX_RATE;
	audio_time_base = 0.0;
}

bool VideoStreamPlaybackFFmpeg::_open_subtitle_stream(int p_track_idx) {
	_close_subtitle_stream();

#ifdef FFMPEG_ENABLE_LIBASS
	if (!format_ctx || p_track_idx < 0 || width <= 0 || height <= 0) {
		return false;
	}

	int found_sub = -1;
	int sub_counter = 0;
	for (unsigned int i = 0; i < format_ctx->nb_streams; i++) {
		if (format_ctx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_SUBTITLE) {
			if (sub_counter == p_track_idx) {
				found_sub = (int)i;
				break;
			}
			sub_counter++;
		}
	}

	if (found_sub < 0) {
		return false;
	}

	AVStream *s_stream = format_ctx->streams[found_sub];
	const AVCodec *s_codec = avcodec_find_decoder(s_stream->codecpar->codec_id);
	if (!s_codec) {
		return false;
	}

	sub_codec_ctx = avcodec_alloc_context3(s_codec);
	if (!sub_codec_ctx) {
		return false;
	}

	if (avcodec_parameters_to_context(sub_codec_ctx, s_stream->codecpar) < 0) {
		_close_subtitle_stream();
		return false;
	}

	sub_codec_ctx->flags2 |= AV_CODEC_FLAG2_RO_FLUSH_NOOP;

	if (avcodec_open2(sub_codec_ctx, s_codec, nullptr) < 0) {
		_close_subtitle_stream();
		return false;
	}

	ass_library = ass_library_init();
	if (!ass_library) {
		_close_subtitle_stream();
		return false;
	}
	ass_set_message_cb(ass_library, _ass_msg_cb, nullptr);

	_load_ass_fonts();

	ass_renderer = ass_renderer_init(ass_library);
	if (!ass_renderer) {
		_close_subtitle_stream();
		return false;
	}

	ass_set_frame_size(ass_renderer, width, height);
	ass_set_storage_size(ass_renderer, width, height);
	ass_set_fonts(ass_renderer, nullptr, "sans-serif", ASS_FONTPROVIDER_AUTODETECT, nullptr, 1);

	ass_track = ass_new_track(ass_library);
	if (!ass_track) {
		_close_subtitle_stream();
		return false;
	}

	if (sub_codec_ctx->subtitle_header && sub_codec_ctx->subtitle_header_size > 0) {
		ass_process_codec_private(ass_track, (char *)sub_codec_ctx->subtitle_header, sub_codec_ctx->subtitle_header_size);
	}

	subtitle_stream_idx = found_sub;
	sub_time_base = av_q2d(s_stream->time_base);
	return true;
#else
	return false;
#endif
}

void VideoStreamPlaybackFFmpeg::_close_subtitle_stream() {
#ifdef FFMPEG_ENABLE_LIBASS
	if (ass_track) {
		ass_free_track(ass_track);
		ass_track = nullptr;
	}
	if (ass_renderer) {
		ass_renderer_done(ass_renderer);
		ass_renderer = nullptr;
	}
	if (ass_library) {
		ass_library_done(ass_library);
		ass_library = nullptr;
	}
#endif
	if (sub_codec_ctx) {
		avcodec_free_context(&sub_codec_ctx);
	}
	subtitle_stream_idx = -1;
	sub_time_base = 0.0;
}

void VideoStreamPlaybackFFmpeg::_load_ass_fonts() {
#ifdef FFMPEG_ENABLE_LIBASS
	if (!format_ctx || !ass_library) {
		return;
	}

	for (unsigned int i = 0; i < format_ctx->nb_streams; i++) {
		AVStream *st = format_ctx->streams[i];
		if (st->codecpar->codec_type != AVMEDIA_TYPE_ATTACHMENT || !st->codecpar->extradata || st->codecpar->extradata_size <= 0) {
			continue;
		}

		AVDictionaryEntry *fn_tag = av_dict_get(st->metadata, "filename", nullptr, 0);
		AVDictionaryEntry *mime_tag = av_dict_get(st->metadata, "mimetype", nullptr, 0);

		String fname = fn_tag ? String::utf8(fn_tag->value) : String();
		String mime = mime_tag ? String::utf8(mime_tag->value).to_lower() : String();
		String ext = fname.get_extension().to_lower();

		bool is_font = mime.find("font") >= 0 || mime.find("truetype") >= 0 || mime.find("opentype") >= 0 ||
				ext == "ttf" || ext == "otf" || ext == "ttc";

		if (is_font) {
			CharString fn_utf8 = fname.utf8();
			ass_add_font(ass_library, (char *)fn_utf8.get_data(), (char *)st->codecpar->extradata, st->codecpar->extradata_size);
		}
	}
#endif
}

void VideoStreamPlaybackFFmpeg::_process_subtitle_packet(AVPacket *p_packet) {
#ifdef FFMPEG_ENABLE_LIBASS
	if (!sub_codec_ctx || !ass_track || !p_packet) {
		return;
	}

	AVSubtitle sub;
	memset(&sub, 0, sizeof(sub));
	int got_subtitle = 0;

	int ret = avcodec_decode_subtitle2(sub_codec_ctx, &sub, &got_subtitle, p_packet);
	if (ret >= 0 && got_subtitle) {
		int64_t start_ms = 0;
		if (sub.pts != AV_NOPTS_VALUE) {
			start_ms = av_rescale_q(sub.pts, AV_TIME_BASE_Q, av_make_q(1, 1000));
		} else if (p_packet->pts != AV_NOPTS_VALUE && sub_time_base > 0.0) {
			start_ms = (int64_t)((double)p_packet->pts * sub_time_base * 1000.0);
		}
		start_ms += (int64_t)sub.start_display_time;

		int64_t duration_ms = 0;
		if (sub.end_display_time > sub.start_display_time && sub.end_display_time != UINT32_MAX) {
			duration_ms = (int64_t)(sub.end_display_time - sub.start_display_time);
		} else if (p_packet->duration > 0 && sub_time_base > 0.0) {
			duration_ms = (int64_t)((double)p_packet->duration * sub_time_base * 1000.0);
		}

		for (unsigned int i = 0; i < sub.num_rects; i++) {
			AVSubtitleRect *rect = sub.rects[i];
			if (rect && rect->type == SUBTITLE_ASS && rect->ass) {
				ass_process_chunk(ass_track, rect->ass, (int)strlen(rect->ass), (long long)start_ms, (long long)duration_ms);
			}
		}
	}

	avsubtitle_free(&sub);
#endif
}

void VideoStreamPlaybackFFmpeg::_render_subtitles(uint8_t *p_rgba, double p_pts_sec) {
#ifdef FFMPEG_ENABLE_LIBASS
	if (!ass_renderer || !ass_track || !p_rgba || width <= 0 || height <= 0) {
		return;
	}

	int detect_change = 0;
	long long now_ms = (long long)(p_pts_sec * 1000.0);
	ASS_Image *img = ass_render_frame(ass_renderer, ass_track, now_ms, &detect_change);

	while (img) {
		uint8_t r = (img->color >> 24) & 0xFF;
		uint8_t g = (img->color >> 16) & 0xFF;
		uint8_t b = (img->color >> 8) & 0xFF;
		uint8_t a = 255 - (img->color & 0xFF);

		if (a > 0 && img->w > 0 && img->h > 0) {
			for (int y = 0; y < img->h; y++) {
				int py = img->dst_y + y;
				if (py < 0 || py >= height) {
					continue;
				}
				const uint8_t *src_row = img->bitmap + y * img->stride;
				uint8_t *dst_row = p_rgba + py * width * 4;

				for (int x = 0; x < img->w; x++) {
					int px = img->dst_x + x;
					if (px < 0 || px >= width) {
						continue;
					}
					uint8_t k = src_row[x];
					if (k == 0) {
						continue;
					}
					int alpha = (a * k) / 255;
					int inv_alpha = 255 - alpha;
					uint8_t *dst_px = dst_row + px * 4;
					dst_px[0] = (uint8_t)((dst_px[0] * inv_alpha + r * alpha) / 255);
					dst_px[1] = (uint8_t)((dst_px[1] * inv_alpha + g * alpha) / 255);
					dst_px[2] = (uint8_t)((dst_px[2] * inv_alpha + b * alpha) / 255);
				}
			}
		}

		img = img->next;
	}
#endif
}

void VideoStreamPlaybackFFmpeg::_flush_decoders() {
	if (video_codec_ctx) {
		avcodec_flush_buffers(video_codec_ctx);
	}
	if (audio_codec_ctx) {
		avcodec_flush_buffers(audio_codec_ctx);
	}
	if (sub_codec_ctx) {
		avcodec_flush_buffers(sub_codec_ctx);
	}
	if (swr_ctx) {
		swr_close(swr_ctx);
		swr_init(swr_ctx);
	}
}

bool VideoStreamPlaybackFFmpeg::_decode_step() {
	if (!format_ctx || !video_codec_ctx || !packet || !video_frame) {
		return false;
	}

	if (audio_codec_ctx && audio_frame) {
		while (avcodec_receive_frame(audio_codec_ctx, audio_frame) == 0) {
			_mix_audio_frame(audio_frame);
		}
	}

	int v_ret = avcodec_receive_frame(video_codec_ctx, video_frame);
	if (v_ret == 0) {
		_convert_video_frame(video_frame);
		return true;
	}
	if (v_ret == AVERROR_EOF) {
		eof_reached = true;
		return false;
	}

	while (true) {
		int read_ret = av_read_frame(format_ctx, packet);
		if (read_ret < 0) {
			avcodec_send_packet(video_codec_ctx, nullptr);
			if (audio_codec_ctx && audio_frame) {
				avcodec_send_packet(audio_codec_ctx, nullptr);
				while (avcodec_receive_frame(audio_codec_ctx, audio_frame) == 0) {
					_mix_audio_frame(audio_frame);
				}
			}

			if (avcodec_receive_frame(video_codec_ctx, video_frame) == 0) {
				_convert_video_frame(video_frame);
				return true;
			}

			eof_reached = true;
			return false;
		}

		if (packet->stream_index == video_stream_idx) {
			int send_ret = avcodec_send_packet(video_codec_ctx, packet);
			av_packet_unref(packet);

			if (send_ret >= 0 || send_ret == AVERROR(EAGAIN)) {
				if (avcodec_receive_frame(video_codec_ctx, video_frame) == 0) {
					_convert_video_frame(video_frame);
					return true;
				}
			}
		} else if (packet->stream_index == audio_stream_idx && audio_codec_ctx && audio_frame) {
			avcodec_send_packet(audio_codec_ctx, packet);
			av_packet_unref(packet);

			while (avcodec_receive_frame(audio_codec_ctx, audio_frame) == 0) {
				_mix_audio_frame(audio_frame);
			}
		} else if (packet->stream_index == subtitle_stream_idx && sub_codec_ctx) {
			_process_subtitle_packet(packet);
			av_packet_unref(packet);
		} else {
			av_packet_unref(packet);
		}
	}
}

void VideoStreamPlaybackFFmpeg::_convert_video_frame(AVFrame *p_frame) {
	if (!p_frame || width <= 0 || height <= 0) {
		return;
	}

	sws_ctx = sws_getCachedContext(
			sws_ctx,
			p_frame->width,
			p_frame->height,
			(AVPixelFormat)p_frame->format,
			width,
			height,
			AV_PIX_FMT_RGBA,
			SWS_BILINEAR,
			nullptr,
			nullptr,
			nullptr);

	if (!sws_ctx) {
		return;
	}

	int64_t pts = p_frame->best_effort_timestamp;
	if (pts == AV_NOPTS_VALUE) {
		pts = p_frame->pts;
	}

	if (pts != AV_NOPTS_VALUE && video_time_base > 0.0) {
		current_frame_pts = (double)pts * video_time_base;
	} else {
		current_frame_pts += frame_duration;
	}

	{
		PoolVector<uint8_t>::Write w = frame_data.write();
		uint8_t *dst_data[4] = { w.ptr(), nullptr, nullptr, nullptr };
		int dst_linesize[4] = { width * 4, 0, 0, 0 };
		sws_scale(sws_ctx, p_frame->data, p_frame->linesize, 0, p_frame->height, dst_data, dst_linesize);
		_render_subtitles(w.ptr(), current_frame_pts);
	}

	has_video_frame = true;
	frame_dirty = true;
}

void VideoStreamPlaybackFFmpeg::_mix_audio_frame(AVFrame *p_frame) {
	if (!mix_callback || !swr_ctx || !audio_codec_ctx || !p_frame || audio_channels <= 0) {
		return;
	}

	int src_rate = audio_codec_ctx->sample_rate > 0 ? audio_codec_ctx->sample_rate : audio_sample_rate;
	int64_t delay = swr_get_delay(swr_ctx, src_rate);
	int out_samples = (int)av_rescale_rnd(delay + p_frame->nb_samples, audio_sample_rate, src_rate, AV_ROUND_UP);
	if (out_samples <= 0) {
		return;
	}

	int required_floats = out_samples * audio_channels;
	if (required_floats > audio_resample_capacity) {
		float *new_buf = (float *)memrealloc(audio_resample_buffer, (size_t)required_floats * sizeof(float));
		if (!new_buf) {
			return;
		}
		audio_resample_buffer = new_buf;
		audio_resample_capacity = required_floats;
	}

	uint8_t *out_ptr = (uint8_t *)audio_resample_buffer;
	int converted = swr_convert(
			swr_ctx,
			&out_ptr,
			out_samples,
			(const uint8_t **)p_frame->extended_data,
			p_frame->nb_samples);

	int offset = 0;
	while (offset < converted) {
		int mixed = mix_callback(mix_udata, audio_resample_buffer + offset * audio_channels, converted - offset);
		if (mixed <= 0) {
			break;
		}
		offset += mixed;
	}
}

void VideoStreamPlaybackFFmpeg::_upload_texture() {
	if (!frame_dirty || texture.is_null() || width <= 0 || height <= 0) {
		return;
	}

	Ref<Image> img = memnew(Image(width, height, false, Image::FORMAT_RGBA8, frame_data));
	texture->set_data(img);
	frame_dirty = false;
}

void VideoStreamPlaybackFFmpeg::set_file(const String &p_file) {
	file_path = p_file;
	_open();
}

void VideoStreamPlaybackFFmpeg::stop() {
	playing = false;
	paused = false;
	if (format_ctx) {
		seek(0.0f);
	}
}

void VideoStreamPlaybackFFmpeg::play() {
	if (!format_ctx) {
		if (_open() != OK) {
			playing = false;
			return;
		}
	}

	if (eof_reached) {
		seek(0.0f);
	}

	playing = true;
	paused = false;

	if (!has_video_frame && !eof_reached) {
		if (_decode_step()) {
			_upload_texture();
		}
	}
}

bool VideoStreamPlaybackFFmpeg::is_playing() const {
	return playing;
}

void VideoStreamPlaybackFFmpeg::set_paused(bool p_paused) {
	paused = p_paused;
}

bool VideoStreamPlaybackFFmpeg::is_paused() const {
	return paused;
}

void VideoStreamPlaybackFFmpeg::set_loop(bool p_enable) {
	loop = p_enable;
}

bool VideoStreamPlaybackFFmpeg::has_loop() const {
	return loop;
}

float VideoStreamPlaybackFFmpeg::get_length() const {
	return (float)length_sec;
}

float VideoStreamPlaybackFFmpeg::get_playback_position() const {
	return (float)playback_time;
}

void VideoStreamPlaybackFFmpeg::seek(float p_time) {
	if (!format_ctx) {
		return;
	}

	double target_sec = MAX(0.0, (double)p_time);
	if (length_sec > 0.0 && target_sec > length_sec) {
		target_sec = length_sec;
	}

	int64_t seek_target = (int64_t)(target_sec * (double)AV_TIME_BASE);
	if (av_seek_frame(format_ctx, -1, seek_target, AVSEEK_FLAG_BACKWARD) < 0) {
		return;
	}

	_flush_decoders();
	eof_reached = false;
	has_video_frame = false;
	playback_time = target_sec;
	current_frame_pts = target_sec;

	AudioMixCallback saved_cb = mix_callback;
	mix_callback = nullptr;

	while (!eof_reached) {
		if (!_decode_step()) {
			break;
		}
		if (current_frame_pts + frame_duration >= target_sec) {
			break;
		}
	}

	mix_callback = saved_cb;
	_upload_texture();
}

void VideoStreamPlaybackFFmpeg::set_audio_track(int p_idx) {
	requested_audio_track = p_idx;
	if (format_ctx) {
		_open_audio_stream(requested_audio_track);
	}
}

void VideoStreamPlaybackFFmpeg::set_subtitle_track(int p_idx) {
	requested_subtitle_track = p_idx;
	if (format_ctx) {
		_open_subtitle_stream(requested_subtitle_track);
	}
}

int VideoStreamPlaybackFFmpeg::get_subtitle_track() const {
	return requested_subtitle_track;
}

Ref<Texture> VideoStreamPlaybackFFmpeg::get_texture() const {
	return texture;
}

void VideoStreamPlaybackFFmpeg::update(float p_delta) {
	if (!playing || paused || !format_ctx) {
		return;
	}

	playback_time += (double)p_delta;

	if (!has_video_frame && !eof_reached) {
		_decode_step();
	}

	while (!eof_reached && current_frame_pts + frame_duration <= playback_time) {
		if (!_decode_step()) {
			break;
		}
	}

	if (frame_dirty) {
		_upload_texture();
	}

	if (eof_reached) {
		if (loop) {
			seek(0.0f);
		} else {
			playing = false;
		}
	}
}

void VideoStreamPlaybackFFmpeg::set_mix_callback(AudioMixCallback p_callback, void *p_userdata) {
	mix_callback = p_callback;
	mix_udata = p_userdata;
}

int VideoStreamPlaybackFFmpeg::get_channels() const {
	return audio_channels;
}

int VideoStreamPlaybackFFmpeg::get_mix_rate() const {
	return audio_sample_rate;
}

VideoStreamPlaybackFFmpeg::VideoStreamPlaybackFFmpeg() {
}

VideoStreamPlaybackFFmpeg::~VideoStreamPlaybackFFmpeg() {
	_close();
}

void VideoStreamFFmpeg::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_file", "file"), &VideoStreamFFmpeg::set_file);
	ClassDB::bind_method(D_METHOD("get_file"), &VideoStreamFFmpeg::get_file);
	ClassDB::bind_method(D_METHOD("set_subtitle_track", "track"), &VideoStreamFFmpeg::set_subtitle_track);
	ClassDB::bind_method(D_METHOD("get_subtitle_track"), &VideoStreamFFmpeg::get_subtitle_track);

	ADD_PROPERTY(PropertyInfo(Variant::STRING, "file", PROPERTY_HINT_FILE, "*.mp4,*.mkv,*.avi,*.mov,*.flv,*.m4v,*.mpg,*.mpeg,*.wmv,*.ts"), "set_file", "get_file");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "subtitle_track", PROPERTY_HINT_RANGE, "-1,128,1"), "set_subtitle_track", "get_subtitle_track");
}

void VideoStreamFFmpeg::set_file(const String &p_file) {
	if (file == p_file) {
		return;
	}
	file = p_file;
	emit_changed();
}

String VideoStreamFFmpeg::get_file() const {
	return file;
}

void VideoStreamFFmpeg::set_audio_track(int p_track) {
	audio_track = p_track;
}

void VideoStreamFFmpeg::set_subtitle_track(int p_track) {
	subtitle_track = p_track;
}

int VideoStreamFFmpeg::get_subtitle_track() const {
	return subtitle_track;
}

Ref<VideoStreamPlayback> VideoStreamFFmpeg::instance_playback() {
	Ref<VideoStreamPlaybackFFmpeg> pb;
	pb.instance();
	pb->set_audio_track(audio_track);
	pb->set_subtitle_track(subtitle_track);
	pb->set_file(file);
	return pb;
}

VideoStreamFFmpeg::VideoStreamFFmpeg() {
}

VideoStreamFFmpeg::~VideoStreamFFmpeg() {
}

#if VERSION_MAJOR == 3 && VERSION_MINOR >= 4
RES ResourceFormatLoaderFFmpeg::load(const String &p_path, const String &p_original_path, Error *r_error, bool p_no_subresource_cache) {
#else
RES ResourceFormatLoaderFFmpeg::load(const String &p_path, const String &p_original_path, Error *r_error) {
#endif
	Ref<VideoStreamFFmpeg> stream;
	stream.instance();
	stream->set_file(p_path);

	if (r_error) {
		*r_error = OK;
	}
	return stream;
}

void ResourceFormatLoaderFFmpeg::get_recognized_extensions(List<String> *p_extensions) const {
	p_extensions->push_back("mp4");
	p_extensions->push_back("mkv");
	p_extensions->push_back("avi");
	p_extensions->push_back("mov");
	p_extensions->push_back("flv");
	p_extensions->push_back("m4v");
	p_extensions->push_back("mpg");
	p_extensions->push_back("mpeg");
	p_extensions->push_back("wmv");
	p_extensions->push_back("ts");
}

bool ResourceFormatLoaderFFmpeg::handles_type(const String &p_type) const {
	return ClassDB::is_parent_class(p_type, "VideoStream");
}

String ResourceFormatLoaderFFmpeg::get_resource_type(const String &p_path) const {
	String ext = p_path.get_extension().to_lower();
	List<String> exts;
	get_recognized_extensions(&exts);

	for (List<String>::Element *E = exts.front(); E; E = E->next()) {
		if (E->get() == ext) {
			return "VideoStreamFFmpeg";
		}
	}
	return "";
}
