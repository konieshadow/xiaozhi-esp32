#ifndef _APPLICATION_H_
#define _APPLICATION_H_

#include <freertos/FreeRTOS.h>
#include <freertos/event_groups.h>
#include <freertos/task.h>
#include <esp_timer.h>

#include <string>
#include <mutex>
#include <deque>
#include <memory>
#include <functional>
#include <vector>

#include "protocol.h"
#include "kids_english_protocol.h"
#include "ota.h"
#include "audio_service.h"
#include "device_state.h"
#include "device_state_machine.h"

// Main event bits
#define MAIN_EVENT_SCHEDULE             (1 << 0)
#define MAIN_EVENT_SEND_AUDIO           (1 << 1)
#define MAIN_EVENT_WAKE_WORD_DETECTED   (1 << 2)
#define MAIN_EVENT_VAD_CHANGE           (1 << 3)
#define MAIN_EVENT_ERROR                (1 << 4)
#define MAIN_EVENT_ACTIVATION_DONE      (1 << 5)
#define MAIN_EVENT_CLOCK_TICK           (1 << 6)
#define MAIN_EVENT_NETWORK_CONNECTED    (1 << 7)
#define MAIN_EVENT_NETWORK_DISCONNECTED (1 << 8)
#define MAIN_EVENT_TOGGLE_CHAT          (1 << 9)
#define MAIN_EVENT_START_LISTENING      (1 << 10)
#define MAIN_EVENT_STOP_LISTENING       (1 << 11)
#define MAIN_EVENT_STATE_CHANGED        (1 << 12)
#define MAIN_EVENT_KIDS_RECORDING_CHECK (1 << 13)


enum AecMode {
    kAecOff,
    kAecOnDeviceSide,
    kAecOnServerSide,
};

class Application {
public:
    static Application& GetInstance() {
        static Application instance;
        return instance;
    }
    // Delete copy constructor and assignment operator
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    /**
     * Initialize the application
     * This sets up display, audio, network callbacks, etc.
     * Network connection starts asynchronously.
     */
    void Initialize();

    /**
     * Run the main event loop
     * This function runs in the main task and never returns.
     * It handles all events including network, state changes, and user interactions.
     */
    void Run();

    DeviceState GetDeviceState() const { return state_machine_.GetState(); }
    bool IsVoiceDetected() const { return audio_service_.IsVoiceDetected(); }
    
    /**
     * Request state transition
     * Returns true if transition was successful
     */
    bool SetDeviceState(DeviceState state);

    /**
     * Schedule a callback to be executed in the main task
     */
    void Schedule(std::function<void()>&& callback);

    /**
     * Alert with status, message, emotion and optional sound
     */
    void Alert(const char* status, const char* message, const char* emotion = "", const std::string_view& sound = "");
    void DismissAlert();

    void AbortSpeaking(AbortReason reason);

    /**
     * Toggle chat state (event-based, thread-safe)
     * Sends MAIN_EVENT_TOGGLE_CHAT to be handled in Run()
     */
    void ToggleChatState();

    /**
     * Start listening (event-based, thread-safe)
     * Sends MAIN_EVENT_START_LISTENING to be handled in Run()
     */
    void StartListening();

    /**
     * Stop listening (event-based, thread-safe)
     * Sends MAIN_EVENT_STOP_LISTENING to be handled in Run()
     */
    void StopListening();

    void Reboot();
    void WakeWordInvoke(const std::string& wake_word);
    bool UpgradeFirmware(const std::string& url, const std::string& version = "");
    bool CanEnterSleepMode();
    void SendMcpMessage(const std::string& payload);
    void RegisterMcpBroadcastCallback(std::function<void(const std::string&)> callback);
    void SetAecMode(AecMode mode);
    AecMode GetAecMode() const { return aec_mode_; }
    void PlaySound(const std::string_view& sound);
    AudioService& GetAudioService() { return audio_service_; }
    void ShowDebugInfo();
    void ClearDebugMessages();
    void AdjustOutputVolume(int delta);
    void SetOutputVolume(int volume);
    void SendSimulatedRecording(const std::string& text);
    void StartKidsEnglishSelfTest();
    void StartKidsEnglishSelfTestRecordingCaption();
    void StopKidsEnglishSelfTestRecordingCaption();
    void SetKidsEnglishEnvironment(KidsEnglishProtocol::Environment environment);
    void MarkKidsEnglishConversationStarted();
    
    /**
     * Reset protocol resources (thread-safe)
     * Can be called from any task to release resources allocated after network connected
     * This includes closing audio channel, resetting protocol and ota objects
     */
    void ResetProtocol();

private:
    Application();
    ~Application();

    std::mutex mutex_;
    std::deque<std::function<void()>> main_tasks_;
    std::unique_ptr<Protocol> protocol_;
    EventGroupHandle_t event_group_ = nullptr;
    esp_timer_handle_t clock_timer_handle_ = nullptr;
    esp_timer_handle_t kids_english_recording_timer_handle_ = nullptr;
    DeviceStateMachine state_machine_;
    ListeningMode listening_mode_ = kListeningModeAutoStop;
    AecMode aec_mode_ = kAecOff;
    std::string last_error_message_;
    AudioService audio_service_;
    std::unique_ptr<Ota> ota_;

    std::function<void(const std::string&)> mcp_broadcast_callback_;

    bool has_server_time_ = false;
    bool aborted_ = false;
    bool assets_version_checked_ = false;
    bool play_popup_on_listening_ = false;  // Flag to play popup sound after state changes to listening
    int clock_ticks_ = 0;
    TaskHandle_t activation_task_handle_ = nullptr;
    TaskHandle_t kids_english_open_channel_task_handle_ = nullptr;
    TaskHandle_t kids_english_self_test_task_handle_ = nullptr;
    TaskHandle_t kids_english_submit_recording_task_handle_ = nullptr;
    TaskHandle_t kids_english_simulated_recording_task_handle_ = nullptr;
    std::deque<std::string> kids_english_simulated_recording_queue_;
    std::vector<int16_t> kids_english_simulated_recording_pcm_;
    std::string kids_english_simulated_recording_text_;
    bool kids_english_recording_detector_active_ = false;
    bool kids_english_recording_has_voice_ = false;
    bool kids_english_recording_vad_speaking_ = false;
    bool kids_english_recording_ignore_current_speech_ = false;
    bool kids_english_simulated_recording_active_ = false;
    bool kids_english_simulated_submit_requested_ = false;
    bool kids_english_reload_protocol_pending_ = false;
    bool kids_english_reset_protocol_pending_ = false;
    bool kids_english_recording_caption_active_ = false;
    bool kids_english_recording_caption_self_test_ = false;
    int kids_english_recording_caption_tick_ = 0;
    void ReloadKidsEnglishProtocol();
    bool kids_english_submission_waiting_for_response_ = false;
    int kids_english_daily_conversation_count_ = 0;
    int kids_english_daily_conversation_yday_ = -1;
    int64_t kids_english_recording_started_at_ms_ = 0;
    int64_t kids_english_recording_silence_started_at_ms_ = 0;
    int64_t kids_english_recording_speech_candidate_started_at_ms_ = 0;
    int64_t kids_english_recording_confirmed_speech_started_at_ms_ = 0;
    int64_t kids_english_recording_confirmed_voice_started_at_ms_ = 0;
    int64_t kids_english_recording_valid_speech_ms_ = 0;


    // Event handlers
    void HandleStateChangedEvent();
    void HandleToggleChatEvent();
    void HandleStartListeningEvent();
    void HandleStopListeningEvent();
    void HandleNetworkConnectedEvent();
    void HandleNetworkDisconnectedEvent();
    void HandleActivationDoneEvent();
    void HandleWakeWordDetectedEvent();
    void ContinueOpenAudioChannel(ListeningMode mode);
    void ContinueWakeWordInvoke(const std::string& wake_word);
    void FinishWakeWordInvoke(const std::string& wake_word);
    bool StartKidsEnglishOpenAudioChannelTask(ListeningMode mode, std::string wake_word);
    void KidsEnglishOpenAudioChannelTask(ListeningMode mode, std::string wake_word);
    void SubmitKidsEnglishRecording();
    void CancelKidsEnglishRecording(const char* reason);
    bool StartKidsEnglishRecordingSubmission(std::vector<int16_t>&& pcm, const char* source);
    bool StartKidsEnglishSimulatedRecordingTask();
    void MaybeStartKidsEnglishSelfTest();
    void KidsEnglishSelfTestTask();
    void FinishKidsEnglishSelfTest(bool passed);
    void KidsEnglishSubmitRecordingTask(std::vector<int16_t> pcm);
    void KidsEnglishSimulatedRecordingTask(std::string text);
    bool AppendKidsEnglishSimulatedRecordingSegment(const std::string& text,
                                                    std::vector<int16_t>&& pcm);
    void StartKidsEnglishRecordingDetection();
    void StopKidsEnglishRecordingDetection();
    void StartKidsEnglishRecordingCheckTimer();
    void StopKidsEnglishRecordingCheckTimer();
    void HandleKidsEnglishVadChange(bool speaking);
    void CheckKidsEnglishRecordingAutoStop();
    void StartKidsEnglishRecordingCaption();
    void StopKidsEnglishRecordingCaption();
    void UpdateKidsEnglishRecordingCaption();
    void ResetKidsEnglishDailyStatusIfNeeded();
    void UpdateKidsEnglishConversationStatus(const char* phase = nullptr);

    // Activation task (runs in background)
    void ActivationTask();

    // Helper methods
    void CheckAssetsVersion();
    void CheckNewVersion();
    void InitializeProtocol();
    void ShowActivationCode(const std::string& code, const std::string& message);
    void SetListeningMode(ListeningMode mode);
    ListeningMode GetDefaultListeningMode() const;
    
    // State change handler called by state machine
    void OnStateChanged(DeviceState old_state, DeviceState new_state);
};


class TaskPriorityReset {
public:
    TaskPriorityReset(BaseType_t priority) {
        original_priority_ = uxTaskPriorityGet(NULL);
        vTaskPrioritySet(NULL, priority);
    }
    ~TaskPriorityReset() {
        vTaskPrioritySet(NULL, original_priority_);
    }

private:
    BaseType_t original_priority_;
};

#endif // _APPLICATION_H_
