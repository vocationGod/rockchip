#include "In.hpp"

class In::Private
{
    friend class In;
private:
    /** 父对象 */
    RTSPServer* parent = nullptr;
    /** 会话 */
    rtsp_session_handle session = nullptr;
    /** 地址 */
    std::string stream;
};

In::In(RTSPServer* parent, const std::string& stream)
    : d(std::unique_ptr<Private>(new Private()))
{
    /** 设置父对象 */
    d->parent = parent;

    /** 设置推流地址 */
    d->stream = stream;

    /** 设置送码流回调 */
    setDelegator(std::bind(&In::transmit, this, std::placeholders::_1, std::placeholders::_2));
}

In::~In()
{
    if(isRunning()) {
        pause();
    }
}

bool In::resume()
{
    auto stream = "/" + d->stream;
    d->session = rtsp_new_session(d->parent->server(), stream.c_str());
    if(!d->session) {
        false;
    }

    rtsp_codec_id media = RTSP_CODEC_ID_NONE;
    switch(d->parent->media()) {
    case mpp::Media::H264 : media = RTSP_CODEC_ID_VIDEO_H264; break;
    case mpp::Media::H265 : media = RTSP_CODEC_ID_VIDEO_H265; break;
    }

    if(media == RTSP_CODEC_ID_NONE) {
        return false;
    }

    if(rtsp_set_video(d->session, media, nullptr, 0)) {
        return false;
    }

    if(rtsp_sync_video_ts(d->session, rtsp_get_reltime(), rtsp_get_ntptime())) {
        return false;
    }

    setRunning(true);
    return true;
}

bool In::pause()
{   
    if(isRunning()) {
        rtsp_del_session(d->session);
        d->session = nullptr;
    }

    setRunning(false);
    return true;
}

std::string In::stream() const
{
    return d->stream;
}

bool In::transmit(const std::shared_ptr<mpp::Fragment>& fragment, int timeout)
{
    /** 入队 */
    rtsp_tx_video(d->session, fragment->bits(), fragment->sizeInBytes(), rtsp_get_ntptime());

    /** 10次重试 */
    int times = 10;
    do {
        if(rtsp_do_event(d->parent->server()) <= 0) {
            times = 0;
        } else {
            --times;
        }
    } while(times);

    return true;
}