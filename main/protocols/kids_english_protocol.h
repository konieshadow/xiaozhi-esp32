#ifndef KIDS_ENGLISH_PROTOCOL_H
#define KIDS_ENGLISH_PROTOCOL_H

#include "protocol.h"

#include <freertos/FreeRTOS.h>
#include <freertos/event_groups.h>

#include <chrono>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

class Http;
class WebSocket;

class KidsEnglishProtocol : public Protocol {
public:
    enum class Environment {
        kProduction,
        kDevelopment,
    };

    KidsEnglishProtocol();
    ~KidsEnglishProtocol() override;

    bool Start() override;
    bool OpenAudioChannel() override;
    void CloseAudioChannel(bool send_goodbye = true) override;
    bool IsAudioChannelOpened() const override;
    bool SendAudio(std::unique_ptr<AudioStreamPacket> packet) override;
    bool SendPcmAudio(std::vector<int16_t>&& pcm);
    bool SubmitPcmAudio(std::vector<int16_t>&& pcm);
    bool GenerateSimulatedRecordingPcm(const std::string& text, std::vector<int16_t>& pcm);
    bool RunSelfTest();
    void SetNextConversationTrigger(const std::string& trigger);
    void PrefetchWelcomeAudioAsync(bool refresh_device_hello = false);
    void SendStartListening(ListeningMode mode) override;
    void SendStopListening() override;
    static Environment GetConfiguredEnvironment();
    static std::string GetConfiguredEnvironmentName();
    static std::string GetConfiguredBaseUrl();
    static std::string GetEnvironmentName(Environment environment);
    static std::string GetBaseUrl(Environment environment);
    static void SetConfiguredEnvironment(Environment environment);

protected:
    bool SendText(const std::string& text) override;

private:
    struct ConversationResponse {
        std::string conversation_id;
        std::string turn_id;
        std::string device_state;
        std::string screen_cue;
        std::string audio_format;
        std::string tts_audio_url;
        std::string tts_text;
        std::string request_id;
        bool should_continue_listening = true;
        bool has_tts_text = false;
        int asr_duration_ms = -1;
        int llm_duration_ms = -1;
        int tts_duration_ms = -1;
        int total_duration_ms = -1;
        bool provider_fallback = false;
        std::string provider_error_code;
        bool welcome_audio_cached = false;
        std::string welcome_audio_cache_key;
    };

    struct WelcomeAudioCandidate {
        std::string id;
        std::string tts_text;
        std::string tts_audio_url;
        std::string audio_format;
        std::string status;
        std::string cache_key;
        std::string voice;
    };

    struct WelcomeAudioCacheEntry {
        std::string cache_key;
        std::string voice;
        std::vector<int16_t> pcm;
        int sample_rate = 0;
    };

    struct StandaloneTtsResponse {
        std::string tts_audio_url;
        std::string tts_text;
        std::string audio_format;
        std::string request_id;
        bool has_tts_text = false;
        int tts_duration_ms = -1;
        int total_duration_ms = -1;
        bool provider_fallback = false;
        std::string provider_error_code;
    };

    struct StandaloneAsrResponse {
        std::string transcript;
        std::string audio_format;
        std::string request_id;
        int asr_duration_ms = -1;
        int total_duration_ms = -1;
    };

    struct ServerDisplayCommand {
        std::string command;
        std::string device_state;
        std::string screen_cue;
        std::string text;
        int retry_after_ms = -1;
        bool has_retry_after_ms = false;
    };

    enum class UploadResult {
        kSuccess,
        kFailed,
        kConversationEnded,
    };

    enum class ConversationTransportMode {
        kHttp,
        kWebSocket,
    };

    struct WebSocketTransportConfig {
        bool available = false;
        bool fallback_http = true;
        std::string protocol;
        std::string websocket_url;
        std::string connect_token;
        int ping_interval_ms = 15000;
        int idle_timeout_ms = 300000;
        int max_frame_bytes = 4096;
        int input_sample_rate_hz = 16000;
        int input_channels = 1;
        int input_frame_duration_ms = 20;
        int output_sample_rate_hz = 16000;
        int output_channels = 1;
        int output_max_chunk_bytes = -1;
        int output_pacing_ms = -1;
        int output_backpressure_high_water_bytes = -1;
        int output_backpressure_low_water_bytes = -1;
        bool feature_asr_partial = false;
        bool feature_asr_speech_endpoint = false;
        bool feature_server_vad_auto_end = false;
    };

    struct WsTurnMetrics {
        bool active = false;
        bool turn_complete = false;
        bool fallback_requested = false;
        bool input_audio_active = false;
        bool turn_audio_end_sent = false;
        bool server_auto_end_received = false;
        bool speech_started_received = false;
        bool speech_stopped_received = false;
        bool turn_audio_end_requested = false;
        bool late_turn_end_suppressed = false;
        bool playback_started_sent = false;
        bool playback_finished_sent = false;
        bool output_audio_active = false;
        std::string fallback_reason;
        std::string input_stop_reason;
        std::string turn_audio_end_request_reason;
        std::string turn_audio_end_request_source;
        std::string server_auto_end_reason;
        std::string conversation_id;
        std::string client_turn_id;
        std::string server_turn_id;
        int64_t turn_begin_ms = 0;
        int64_t input_stopped_ms = 0;
        int64_t audio_submitted_ms = 0;
        int64_t speech_started_ms = 0;
        int64_t speech_stopped_ms = 0;
        int64_t turn_audio_end_requested_ms = 0;
        int64_t server_auto_end_ms = 0;
        int64_t assistant_audio_start_ms = 0;
        int64_t first_binary_frame_ms = 0;
        int64_t first_pcm_queue_ms = 0;
        int64_t playback_started_ms = 0;
        int64_t assistant_audio_end_ms = 0;
        int64_t binary_end_ms = 0;
        int64_t turn_complete_ms = 0;
        int64_t playback_finished_ms = 0;
        size_t input_audio_bytes_sent = 0;
        size_t input_audio_frames_sent = 0;
        size_t input_late_frames_suppressed = 0;
        size_t input_late_bytes_suppressed = 0;
        size_t audio_bytes = 0;
        size_t audio_chunks = 0;
        size_t queue_peak_depth = 0;
        size_t queue_min_depth = 0;
        size_t playback_chunks = 0;
        size_t playback_samples = 0;
        size_t jitter_buffer_peak_chunks = 0;
        int jitter_buffer_peak_ms = 0;
        uint32_t underruns = 0;
        uint32_t jitter_rebuffers = 0;
        uint32_t jitter_releases = 0;
        uint32_t input_last_seq = 0;
        int speech_started_seq = -1;
        int speech_stopped_seq = -1;
        int server_auto_end_seq = -1;
    };

    std::string base_url_;
    std::string device_id_;
    std::string device_secret_;
    std::string conversation_id_;
    std::string last_turn_id_;
    std::string next_conversation_trigger_ = "manual";
    int64_t server_time_offset_ms_ = 0;
    bool channel_opened_ = false;
    bool upload_in_progress_ = false;
    bool self_test_in_progress_ = false;
    bool pending_tts_stop_ = false;
    std::string pending_tts_stop_text_;
    std::string pending_tts_stop_end_reason_;
    bool pending_tts_stop_continue_listening_ = true;
    ConversationTransportMode selected_transport_ = ConversationTransportMode::kHttp;
    WebSocketTransportConfig ws_config_;
    std::shared_ptr<WebSocket> websocket_;
    EventGroupHandle_t ws_event_group_ = nullptr;
    uint32_t ws_next_seq_ = 0;
    bool ws_closing_ = false;
    bool ws_waiting_turn_complete_ = false;
    bool ws_should_continue_listening_ = true;
    bool ws_waiting_initial_audio_ = false;
    bool ws_output_audio_active_ = false;
    bool ws_output_audio_finalized_ = false;
    bool ws_output_audio_end_received_ = false;
    bool ws_output_playback_pending_ = false;
    bool ws_output_playback_started_sent_ = false;
    bool ws_output_playback_finished_sent_ = false;
    bool ws_output_playback_queue_drained_ = false;
    bool ws_tts_playback_started_ = false;
    bool ws_url_audio_in_progress_ = false;
    bool welcome_audio_prefetch_in_progress_ = false;
    bool welcome_audio_prefetch_pending_ = false;
    bool welcome_audio_refresh_requested_ = false;
    bool welcome_audio_destroying_ = false;
    std::string welcome_audio_voice_;
    std::string ws_output_audio_transport_;
    std::string ws_output_audio_format_;
    std::string ws_output_audio_url_;
    std::string ws_output_audio_conversation_id_;
    std::string ws_output_audio_turn_id_;
    std::string ws_output_audio_buffer_;
    int ws_output_audio_sample_rate_hz_ = 16000;
    int ws_output_audio_channels_ = 1;
    bool ws_output_jitter_buffering_ = false;
    bool ws_output_jitter_rebuffering_ = false;
    int ws_output_jitter_sample_rate_hz_ = 16000;
    size_t ws_output_jitter_samples_ = 0;
    std::vector<std::vector<int16_t>> ws_output_jitter_chunks_;
    WsTurnMetrics ws_turn_metrics_;
    std::vector<WelcomeAudioCandidate> welcome_audio_candidates_;
    std::vector<WelcomeAudioCacheEntry> welcome_audio_cache_;
    std::vector<std::unique_ptr<AudioStreamPacket>> pending_audio_;
    std::vector<int16_t> pending_pcm_;
    mutable std::mutex mutex_;
    mutable std::mutex ws_send_mutex_;

    std::string BuildUrl(const char* path) const;
    bool RequestJson(const std::string& method, const std::string& path, const std::string& body,
                     cJSON** response_root, int timeout_ms, bool authenticated = true,
                     bool handle_server_display = true);
    void AddDeviceAuthHeaders(Http* http, const std::string& method, const std::string& path,
                              const std::string& body_sha256);
    std::string BuildDeviceHelloBody() const;
    std::string BuildStartConversationBody(const char* trigger) const;
    std::string BuildEndConversationBody(const char* reason) const;
    std::string BuildStandaloneTtsBody(const std::string& text) const;
    std::string BuildWsJsonEnvelope(const std::string& type, cJSON* payload,
                                    const std::string& conversation_id = "",
                                    const std::string& turn_id = "",
                                    bool include_client_ts = false);
    std::string BuildStandaloneAsrMultipartBody(const std::string& boundary, const std::string& wav,
                                                const std::string& prompt_text) const;
    std::string BuildMultipartAudioBody(const std::string& boundary, const std::string& wav,
                                        const std::string& client_turn_id,
                                        const std::string& recorded_at, int duration_ms) const;
    std::string GenerateClientTurnId() const;
    std::string CurrentUnixMillisString() const;
    std::string CurrentIsoTimestamp() const;
    void UpdateServerTimeOffset(const cJSON* server_time);
    void LogDeviceHelloResponse(const cJSON* root) const;
    std::vector<WelcomeAudioCandidate> ParseWelcomeAudioCandidates(const cJSON* root) const;
    void StoreWelcomeAudioCandidates(std::vector<WelcomeAudioCandidate>&& candidates,
                                     const std::string& voice, bool schedule_prefetch = true);
    void PrefetchWelcomeAudioTask();
    bool IsWelcomeAudioCachedLocked(const std::string& cache_key, const std::string& voice) const;
    bool StoreWelcomeAudioCache(const WelcomeAudioCandidate& candidate, std::vector<int16_t>&& pcm,
                                int sample_rate);
    bool TryPlayWelcomeAudioCache(const ConversationResponse& response);
    bool PlayPcmAudio(std::vector<int16_t>&& pcm, int sample_rate);
    void LogWsOutputAudioConfig(const char* source, const WebSocketTransportConfig& config) const;
    void ParseWsOutputAudioConfig(const cJSON* output_audio,
                                  WebSocketTransportConfig& config) const;
    void ParseConversationTransport(const cJSON* root);
    bool CheckHealth(bool set_error = true);
    bool DeviceHello(bool set_error = true, bool schedule_welcome_prefetch = true,
                     bool update_transport = true);
    bool StartConversation(const char* trigger = "manual");
    bool StartHttpConversationWithFreshHello(const char* trigger);
    bool OpenWebSocketConversation(const char* trigger);
    bool ConnectWebSocket();
    bool SendWsSessionOpen();
    bool SendWsConversationStart(const char* trigger);
    bool SendWsConversationEnd(const std::string& conversation_id, const char* reason);
    bool SendWsPlaybackEvent(const char* type, const std::string& conversation_id,
                             const std::string& turn_id);
    bool SendWsTextFrame(const std::string& text);
    bool SendWsAudioFrame(const uint8_t* payload, size_t len, bool end_of_segment,
                          uint32_t* sent_seq = nullptr);
    bool SendWsTurnAudioEndIfNeeded(const std::string& conversation_id,
                                    const std::string& client_turn_id, const char* reason,
                                    const char* source);
    uint32_t NextWsSeq();
    void CloseWebSocket();
    bool IsWebSocketConnectedLocked() const;
    bool IsWebSocketHeartbeatTimedOut() const;
    bool UploadPendingAudio();
    bool UploadPcmAudioForCurrentConversation(std::vector<int16_t>&& pcm);
    bool UploadPcmAudioWebSocket(const std::vector<int16_t>& pcm,
                                 const std::string& conversation_id);
    UploadResult UploadPcmAudio(std::vector<int16_t>&& pcm, const std::string& conversation_id);
    bool RequestStandaloneTts(const std::string& text, StandaloneTtsResponse& response);
    bool UploadStandaloneAsrAudio(const std::string& wav, const std::string& prompt_text,
                                  StandaloneAsrResponse& response);
    bool EndConversation(const std::string& conversation_id);
    bool DownloadAndPlayTtsAudio(const std::string& url);
    bool ParseConversationResponse(const cJSON* root, ConversationResponse& response);
    bool ParseStandaloneTtsResponse(const cJSON* root, StandaloneTtsResponse& response);
    bool ParseStandaloneAsrResponse(const cJSON* root, StandaloneAsrResponse& response);
    std::string CreateWavFile(const std::vector<int16_t>& pcm, int sample_rate) const;
    bool ParsePcm16MonoBytes(const std::string& bytes, std::vector<int16_t>& pcm) const;
    bool ParseWavPcm16Mono(const std::string& wav, std::vector<int16_t>& pcm,
                           int& sample_rate) const;
    bool DownloadWavAudio(const std::string& url, std::vector<int16_t>& pcm, int& sample_rate,
                          std::string* content_type = nullptr);
    bool ReadHttpBody(Http* http, std::string& body);
    bool ShouldContinueConversation(const ConversationResponse& response) const;
    bool ClearServerEndedConversation(const char* reason);
    bool WaitForWsUrlAudioIfNeeded(int timeout_ms);
    bool HandleConversationResponse(const ConversationResponse& response, const char* fallback_text,
                                    bool wait_for_playback = false, bool defer_tts_stop = false,
                                    bool allow_welcome_audio_cache = false);
    void QueuePendingTtsStop(const std::string& text, bool continue_listening,
                             const char* end_reason = nullptr);
    void FlushPendingTtsStop();
    void EmitConversationStop(const std::string& text, bool continue_listening,
                              const char* end_reason);
    bool ParseServerDisplayCommand(const cJSON* display, ServerDisplayCommand& command) const;
    bool ParseErrorDisplayCommand(const cJSON* root, ServerDisplayCommand& command) const;
    bool HandleServerDisplayCommand(const ServerDisplayCommand& command, const char* source);
    bool HandleServerErrorDisplay(const cJSON* root, const char* source);
    void HandleWsServerState(const cJSON* root);
    bool HandleWsAudioPlayback();
    bool HandleWsAudioUrl(const std::string& url);
    void HandleWsAudioUrlAsync(const std::string& url);
    bool HandleWsAudioBuffer();
    bool PushWsPcmAudioChunk(const char* payload, size_t len, int sample_rate);
    bool FlushWsJitterBuffer(const char* reason);
    void ResetWsJitterBufferLocked();
    bool IsWsJitterBufferReadyLocked() const;
    int WsJitterBufferDurationMsLocked() const;
    void ResetWsTurnMetricsLocked();
    void LogWsTurnMetricsLocked(const char* reason) const;
    bool IsCurrentWsTurnEventLocked(const std::string& conversation_id,
                                    const std::string& client_turn_id) const;
    int WsInputDurationMsLocked() const;
    bool IsWsPlaybackFinishedForWaitLocked() const;
    bool WaitForWsPlaybackFinished(const char* step, unsigned turn, int timeout_ms);
    void TrySendWsPlaybackFinished(const char* reason);
    void MaybeEmitWsTtsStopAfterPlayback(const char* reason);
    int64_t NowMs() const;
    std::string ResolveAudioUrl(const std::string& url) const;
    std::string RedactUrlForLog(const std::string& url) const;
    void HandleWsTextFrame(const char* data, size_t len);
    void HandleWsBinaryFrame(const char* data, size_t len);
    void HandleWsSessionReady(const cJSON* root);
    void HandleWsConversationStarted(const cJSON* root);
    void HandleWsAssistantAudioStart(const cJSON* root);
    void HandleWsAssistantAudioEnd(const cJSON* root);
    void HandleWsTurnComplete(const cJSON* root);
    void HandleWsAsrSpeechEndpoint(const cJSON* root, bool stopped);
    void HandleWsTurnAudioAutoEnd(const cJSON* root);
    void HandleWsServerFallback(const cJSON* root);
    void HandleWsError(const cJSON* root);
    void MarkWebSocketFallback();
    bool HandleStandaloneTtsResponse(const StandaloneTtsResponse& response,
                                     bool wait_for_playback = false);
    void OnPcmPlaybackQueued(size_t samples, size_t queue_depth) override;
    void OnAudioPlaybackStarted(size_t samples, size_t remaining_queue_depth) override;
    void OnAudioPlaybackFinished(size_t samples, bool queue_drained) override;
    bool IsConversationEndedError(const cJSON* root) const;
    void EmitTtsMessage(const char* state, const char* text = nullptr,
                        bool continue_listening = true);
    void EmitSttMessage(const std::string& text);
    void EmitAssistantMessage(const std::string& text);
    void EmitEmotion(const char* emotion);
    void EmitConversationStarted();
    void DispatchJson(cJSON* root);
    std::string GetErrorMessage(const cJSON* root) const;
    static std::string TrimTrailingSlash(std::string url);
};

#endif  // KIDS_ENGLISH_PROTOCOL_H
