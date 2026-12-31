#include "dlna_renderer.h"
#include "park_proxy.h"
#include "park_routes.h"

#include <expat.h>

#include <cassert>
#include <cstdio>
#include <string>

namespace {
using namespace allplay;

struct Video final : ParkVideo {
    bool permitted = true, canLoad = true;
    ParkState playback;
    std::string url;
    std::shared_ptr<ParkResources> resources;
    unsigned loads = 0;
    void permitUntil(uint64_t) override {}
    bool allowed() const override { return permitted; }
    bool load(const std::string& value, double seconds) override {
        assert(permitted);
        if (!canLoad) return false;
        ++loads;
        url = value;
        resources.reset();
        playback = {};
        playback.active = true;
        playback.position = seconds;
        return true;
    }
    bool loadWithResources(const std::string& value, double seconds,
                           std::shared_ptr<ParkResources> context) override {
        if (!load(value, seconds)) return false;
        resources = context;
        return true;
    }
    void show() override { playback.visible = true; }
    void mute(bool muted) override { playback.muted = muted; }
    void volume(unsigned level) override { playback.volume = level; }
    void play(bool yes) override {
        assert(playback.active && permitted);
        playback.playWhenReady = yes;
        playback.playing = yes && playback.prepared;
    }
    void seek(double seconds) override { playback.position = seconds; }
    void stop() override { playback = {}; url.clear(); resources.reset(); }
    ParkState state() const override { return playback; }
};

void validXml(const std::string& data) {
    auto p = XML_ParserCreateNS("UTF-8", '|');
    assert(p && XML_Parse(p, data.data(), int(data.size()), XML_TRUE) == XML_STATUS_OK);
    XML_ParserFree(p);
}
bool has(const std::string& data, const std::string& value) {
    return data.find(value) != data.npos;
}

const std::string avt = "AVTransport", rcs = "RenderingControl", cm = "ConnectionManager";
const std::string path = "/dlna/AVTransport/control";
const std::string current = "<CurrentURI>https://media.bilivideo.com/v.mp4?a=1&amp;b=2</CurrentURI>"
    "<CurrentURIMetaData>&lt;DIDL-Lite&gt;Title&amp;amp;Subtitle&lt;/DIDL-Lite&gt;</CurrentURIMetaData>";
const std::string next = "<NextURI><![CDATA[https://media.bilivideo.com/next.m3u8?a=1&b=2]]></NextURI>"
    "<NextURIMetaData><![CDATA[<DIDL-Lite>Next</DIDL-Lite>]]></NextURIMetaData>";

std::string serviceUrn(const std::string& service) { return "urn:schemas-upnp-org:service:" + service + ":1"; }
std::string packet(const std::string& service, const std::string& action, const std::string& args = {}) {
    return "<soap:Envelope xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\">"
        "<soap:Header/><soap:Body><u:" + action + " xmlns:u=\"" + serviceUrn(service) + "\">" +
        (service == cm ? "" : "<InstanceID>0</InstanceID>") + args +
        "</u:" + action + "></soap:Body></soap:Envelope>";
}
std::string invoke(DlnaRenderer& r, const std::string& service, const std::string& action,
                   const std::string& args = {}, int error = 0) {
    auto header = serviceUrn(service) + "#" + action;
    if (service == avt) header = "\"" + header + "\"";
    const auto result = r.soap("/dlna/" + service + "/control", header, packet(service, action, args));
    validXml(result.body);
    if (error) {
        assert(result.reason && result.upnpCode == unsigned(error));
        assert(result.status == 500 && has(result.body, "<errorCode>" + std::to_string(error) + "</errorCode>"));
    } else {
        if (result.status != 200) std::fprintf(stderr, "Action %s failed\n", action.c_str());
        assert(result.status == 200 && has(result.body, action + "Response"));
    }
    return result.body;
}

void descriptions() {
    Video v;
    DlnaRenderer r(v);
    auto doc = r.description("/description.xml","example","AllPlay <TV> & \"screencast\"");
    validXml(doc);
    assert(has(doc,"<UDN>uuid:example</UDN>") && has(doc, "MediaRenderer:1"));
    assert(has(doc,"AllPlay &lt;TV&gt; &amp; &quot;screencast&quot;"));
    assert(r.description("/missing","").empty());
    for (const auto& name : {avt,rcs,cm}) {
        auto base = "/dlna/" + name;
        assert(has(doc, serviceUrn(name)) && has(doc, base +