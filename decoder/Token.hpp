#pragma once

#ifdef MPP_FORMAT_MAP_TOKENS
#undef MPP_FORMAT_MAP_TOKENS
#endif

#ifdef MPP_MEDIA_MAP_TOKENS
#undef MPP_MEDIA_MAP_TOKENS
#endif

#ifdef MPP_FORMAT_META_DATA
#undef MPP_FORMAT_META_DATA
#endif

#ifdef MPP_FORMAT_CREATE_CASE
#undef MPP_FORMAT_CREATE_CASE
#endif

#ifdef MPP_H264_NALU_MAP_TOKENS
#undef MPP_H264_NALU_MAP_TOKENS
#endif

#ifdef MPP_H265_NALU_MAP_TOKENS
#undef MPP_H265_NALU_MAP_TOKENS
#endif

#define MPP_FORMAT_CREATE_CASE(name, value, m0, m1, m2, m3, m4, m5)    case mpp::Format::name : planes = m0; bits = m1; hs = m2; vs = m3; wa = m4; ha = m5; break;
#define MPP_FORMAT_META_DATA(format, planes, bits, hs, vs, wa, ha) \
    switch(format) { \
        MPP_FORMAT_TOKENS(MPP_FORMAT_CREATE_CASE) \
    }

#define MPP_FORMAT_MAP_TOKENS(F) \
    F(GREY,         RK_FMT_YUV400SP)              \
    F(YUV420P,      RK_FMT_YUV420P)               \
    F(YUV422P,      RK_FMT_YUV422P)               \
    F(YUV420SP,     RK_FMT_YUV420SP)              \
    F(YUV422SP,     RK_FMT_YUV422SP)              \
    F(YUYV,         RK_FMT_YUV422_YUYV)           \
    F(UYVY,         RK_FMT_YUV422_UYVY)           \
    F(YVYU,         RK_FMT_YUV422_YVYU)           \
    F(VYUY,         RK_FMT_YUV422_VYUY)           \
    F(YVU420P,      RK_FMT_YUV420P_VU)            \
    F(YVU420SP,     RK_FMT_YUV420SP_VU)           \
    F(YVU422SP,     RK_FMT_YUV422SP_VU)           \
    F(YUV444P,      RK_FMT_YUV444P)               \
    F(YUV444SP,     RK_FMT_YUV444SP)              \
    F(YUV420SP10,   RK_FMT_YUV420SP_10BIT)        \
    F(RGB888,       RK_FMT_RGB888)                \
    F(BGR888,       RK_FMT_BGR888)                \
    F(ARGB8888,     RK_FMT_ARGB8888)              \
    F(ABGR8888,     RK_FMT_ABGR8888)              \
    F(BGRA8888,     RK_FMT_BGRA8888)              \
    F(RGBA8888,     RK_FMT_RGBA8888)              \
    F(SBGGR8,       RK_FMT_RGB_BAYER_SBGGR_8BPP)  \
    F(SGBRG8,       RK_FMT_RGB_BAYER_SGBRG_8BPP)  \
    F(SGRBG8,       RK_FMT_RGB_BAYER_SGRBG_8BPP)  \
    F(SRGGB8,       RK_FMT_RGB_BAYER_SRGGB_8BPP)  \
    F(SBGGR10,      RK_FMT_RGB_BAYER_SBGGR_10BPP) \
    F(SGBRG10,      RK_FMT_RGB_BAYER_SGBRG_10BPP) \
    F(SGRBG10,      RK_FMT_RGB_BAYER_SGRBG_10BPP) \
    F(SRGGB10,      RK_FMT_RGB_BAYER_SRGGB_10BPP) \
    F(SBGGR12,      RK_FMT_RGB_BAYER_SBGGR_12BPP) \
    F(SGBRG12,      RK_FMT_RGB_BAYER_SGBRG_12BPP) \
    F(SGRBG12,      RK_FMT_RGB_BAYER_SGRBG_12BPP) \
    F(SRGGB12,      RK_FMT_RGB_BAYER_SRGGB_12BPP) \
    F(SBGGR16,      RK_FMT_RGB_BAYER_SBGGR_16BPP) \
    F(SGBRG16,      RK_FMT_RGB_BAYER_SGBRG_16BPP) \
    F(SGRBG16,      RK_FMT_RGB_BAYER_SGRBG_16BPP) \
    F(SRGGB16,      RK_FMT_RGB_BAYER_SRGGB_16BPP)

#define MPP_MEDIA_MAP_TOKENS(F) \
    F(H264,         RK_VIDEO_ID_AVC)             \
    F(H265,         RK_VIDEO_ID_HEVC)            \
    F(MJPEG,        RK_VIDEO_ID_MJPEG)           \
    F(VP8,          RK_VIDEO_ID_VP8)             \
    F(VP9,          RK_VIDEO_ID_VP9)             \
    F(AV1,          RK_VIDEO_ID_AV1)             \
    F(MPEG2,        RK_VIDEO_ID_MPEG2VIDEO)      \
    F(MPEG1,        RK_VIDEO_ID_MPEG1VIDEO)      \
    F(MPEG4,        RK_VIDEO_ID_MPEG4)           \
    F(H261,         RK_VIDEO_ID_Unused)          \
    F(H263,         RK_VIDEO_ID_H263)            \
    F(WMV,          RK_VIDEO_ID_WMV)             \
    F(VC1,          RK_VIDEO_ID_VC1)             \
    F(DV,           RK_VIDEO_ID_Unused)          \
    F(AVS,          RK_VIDEO_ID_AVS)             \
    F(AAC,          RK_AUDIO_ID_Unused)          \
    F(MP3,          RK_AUDIO_ID_MP3)             \
    F(Opus,         RK_AUDIO_ID_OPUS)            \
    F(Vorbis,       RK_AUDIO_ID_VORBIS)          \
    F(FLAC,         RK_AUDIO_ID_FLAC)            \
    F(PCM,          RK_AUDIO_ID_PCM_S16LE)       \
    F(AC3,          RK_AUDIO_ID_Unused)          \
    F(AMR,          RK_AUDIO_ID_AMR_NB)

#define MPP_H264_NALU_MAP_TOKENS(F)\
    F(SEI,      H264E_NALU_SEI     ) \
    F(SPS,      H264E_NALU_SPS     ) \
    F(PPS,      H264E_NALU_PPS     ) \
    F(BSLICE,   H264E_NALU_BSLICE  ) \
    F(PSLICE,   H264E_NALU_PSLICE  ) \
    F(ISLICE,   H264E_NALU_ISLICE  ) \
    F(IDRSLICE, H264E_NALU_IDRSLICE)

#define MPP_H265_NALU_MAP_TOKENS(F)\
    F(VPS,      H265E_NALU_VPS)      \
    F(SEI,      H265E_NALU_SEI)      \
    F(SPS,      H265E_NALU_SPS)      \
    F(PPS,      H265E_NALU_PPS)      \
    F(BSLICE,   H265E_NALU_BSLICE)   \
    F(PSLICE,   H265E_NALU_PSLICE)   \
    F(ISLICE,   H265E_NALU_ISLICE)   \
    F(IDRSLICE, H265E_NALU_IDRSLICE)
