// SPDX-License-Identifier: MPL-2.0

#ifndef VIDEO_STREAM_FFMPEG_H
#define VIDEO_STREAM_FFMPEG_H

#include "core/io/resource_loader.h"
#include "core/os/file_access.h"
#include "core/version.h"
#include "scene/resources/texture.h"
#include "scene/resources/video_stream.h"

typedef struct ass_library ASS_Library;
typedef struct ass_renderer ASS_Renderer;
typedef struct ass_track ASS_Track;
struct AVCodecContext;
struct AVFormatContext;
struct AVFrame;
struct AVIOContext;
struct AVPacket;
struct SwrContext;
struct SwsContext;

class VideoStreamPlaybackFFmpeg : public VideoStreamPlayback {
	GDCLASS(VideoStreamPlaybackFFmpeg, VideoStreamPlayback);

	enum {
		AVIO_BUFFER_SIZE = 32768,
		AUDIO_MIX_RATE = 44100
	};

	String file_path;
	FileAccess *file = nullptr;

	AVIOContext *avio_ctx = nullptr;
	uint8_t *avio_buffer = nullptr;
	AVFormatContext *format_ctx = nullptr;
	AVPacket *packet = nullptr;

	int video_stream_idx = -1;
	AVCodecContext *video_codec_ctx = nullptr;
	AVFrame *video_frame = nullptr;
	SwsContext *sws_ctx = nullptr;

	int audio_stream_idx = -1;
	int requested_audio_track = 0;
	AVCodecContext *audio_codec_ctx = nullptr;
	AVFrame *audio_frame = nullptr;
	SwrContext *swr_ctx = nullptr;

	int subtitle_stream_idx = -1;
	int requested_subtitle_track = 0;
	AVCodecContext *sub_codec_ctx = nullptr;
	double sub_time_base = 0.0;
	ASS_Library *ass_library = nullptr;
	ASS_Renderer *ass_renderer = nullptr;
	ASS_Track *ass_track = nullptr;

	Ref<ImageTexture> texture;
	PoolVector<uint8_t> frame_data;
	int width = 0;
	int height = 0;
	bool frame_dirty = false;

	AudioMixCallback mix_callback = nullptr;
	void *mix_udata = nullptr;
	int audio_channels = 0;
	int audio_sample_rate = AUDIO_MIX_RATE;
	float *audio_resample_buffer = nullptr;
	int audio_resample_capacity = 0;

	bool playing = false;
	bool paused = false;
	bool loop = false;
	bool eof_reached = false;
	bool has_video_frame = false;

	double length_sec = 0.0;
	double playback_time = 0.0;
	double current_frame_pts = 0.0;
	double video_time_base = 0.0;
	double audio_time_base = 0.0;
	double frame_duration = 1.0 / 30.0;

	static int _avio_read_packet(void *p_opaque, uint8_t *p_buf, int p_buf_size);
	static int64_t _avio_seek(void *p_opaque, int64_t p_offset, int p_whence);

	Error _open();
	void _close();
	bool _open_audio_stream(int p_track_idx);
	void _close_audio_stream();

	bool _open_subtitle_stream(int p_track_idx);
	void _close_subtitle_stream();
	void _load_ass_fonts();
	void _process_subtitle_packet(AVPacket *p_packet);
	void _render_subtitles(uint8_t *p_rgba, double p_pts_sec);

	bool _decode_step();
	void _convert_video_frame(AVFrame *p_frame);
	void _mix_audio_frame(AVFrame *p_frame);
	void _upload_texture();
	void _flush_decoders();

public:
	void set_file(const String &p_file);

	virtual void stop();
	virtual void play();

	virtual bool is_playing() const;

	virtual void set_paused(bool p_paused);
	virtual bool is_paused() const;

	virtual void set_loop(bool p_enable);
	virtual bool has_loop() const;

	virtual float get_length() const;

	virtual float get_playback_position() const;
	virtual void seek(float p_time);

	virtual void set_audio_track(int p_idx);
	virtual void set_subtitle_track(int p_idx);
	int get_subtitle_track() const;

	virtual Ref<Texture> get_texture() const;
	virtual void update(float p_delta);

	virtual void set_mix_callback(AudioMixCallback p_callback, void *p_userdata);
	virtual int get_channels() const;
	virtual int get_mix_rate() const;

	VideoStreamPlaybackFFmpeg();
	virtual ~VideoStreamPlaybackFFmpeg();
};

class VideoStreamFFmpeg : public VideoStream {
	GDCLASS(VideoStreamFFmpeg, VideoStream);

	String file;
	int audio_track = 0;
	int subtitle_track = 0;

protected:
	static void _bind_methods();

public:
	void set_file(const String &p_file);
	String get_file() const;

	virtual void set_audio_track(int p_track);
	virtual void set_subtitle_track(int p_track);
	int get_subtitle_track() const;
	virtual Ref<VideoStreamPlayback> instance_playback();

	VideoStreamFFmpeg();
	virtual ~VideoStreamFFmpeg();
};

class ResourceFormatLoaderFFmpeg : public ResourceFormatLoader {
	GDCLASS(ResourceFormatLoaderFFmpeg, ResourceFormatLoader);

public:
#if VERSION_MAJOR == 3 && VERSION_MINOR >= 4
	virtual RES load(const String &p_path, const String &p_original_path = "", Error *r_error = NULL, bool p_no_subresource_cache = false);
#else
	virtual RES load(const String &p_path, const String &p_original_path = "", Error *r_error = NULL);
#endif
	virtual void get_recognized_extensions(List<String> *p_extensions) const;
	virtual bool handles_type(const String &p_type) const;
	virtual String get_resource_type(const String &p_path) const;
};

#endif // VIDEO_STREAM_FFMPEG_H
