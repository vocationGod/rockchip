#include "RTSPServer.hpp"
#include "In.hpp"

class RTSPServer::Private
{
    friend class RTSPServer;
private:
    /** 输入端口 */
    std::unordered_map<std::string, std::shared_ptr<In>> sessions;
    /** 句柄 */
    rtsp_demo_handle server = nullptr;
};

RTSPServer::RTSPServer()
    : d(std::unique_ptr<Private>(new Private()))
{
}

RTSPServer::~RTSPServer()
{
}

bool RTSPServer::start()
{
    d->server = rtsp_new_demo(port());
    if(!d->server) {
        return false;
    }

    setRunning(true);
    return true;
}

bool RTSPServer::stop()
{
    if(isRunning()) {
        d->sessions.clear();
        rtsp_del_demo(d->server);
        d->server = nullptr;
    }
    
    setRunning(false);
    return true;
}

std::shared_ptr<mpp::RTSPServer::In> RTSPServer::in(const std::string &stream)
{
    if(stream.empty()) {
        return nullptr;
    }

    if(!isRunning()) {
        return nullptr;
    }

    auto iter = d->sessions.find(stream);
    if(iter == d->sessions.end()) {
        auto in = std::shared_ptr<In>(new ::In(this, stream));
        d->sessions[stream] = in;
    }

    return d->sessions[stream];
}

rtsp_demo_handle RTSPServer::server() const
{
    return d->server;
}

MPP_REGISTER_RTSPSERVER(RTSPServer)