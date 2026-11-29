#pragma once
#include "CustomWidgets.h"
#include "SFML/Audio.hpp"
#include "SFML/Config.hpp"
#include "Maths.h"
#include "taglib/fileref.h"
#include "qbarseries.h"
#include "qbarset.h"


class Time {
	uint32_t m_hours = 0;
	uint8_t m_minutes = 0;
	uint8_t m_seconds = 0;

public:
	Time(uint64_t seconds) {
		m_hours = seconds / 3600;
		seconds -= 3600 * m_hours;
		m_minutes = seconds / 60;
		m_seconds = seconds - 60 * m_minutes;
	}

	Time operator+(const Time& other) {

		uint64_t seconds = (m_hours + other.m_hours) * 3600;
		seconds += (m_minutes + other.m_minutes) * 60;
		seconds += m_seconds + other.m_seconds;

		return Time(seconds);
	}

	Time& operator+=(const Time& other) {

		uint64_t seconds = (m_hours + other.m_hours) * 3600;
		seconds += (m_minutes + other.m_minutes) * 60;
		seconds += m_seconds + other.m_seconds;

		m_hours = seconds / 3600;
		seconds -= 3600 * m_hours;
		m_minutes = seconds / 60;
		m_seconds = seconds - 60 * m_minutes;

		return *this;
	}

	/*Time operator-(const Time& other) {

		return Time(this->asSeconds());
	}*/
	uint32_t hours()const { return m_hours; }

	uint64_t asSeconds()const {

		uint64_t seconds = m_hours * 3600;
		seconds += m_minutes * 60;
		seconds += m_seconds;
		return seconds;
	}
};


class ToolTip : public QLabel {

	QTimer m_timer;
	QPropertyAnimation* m_pa = nullptr;

public:
	ToolTip(const QString& txt, QWidget* parent = nullptr);

	void setDuration(int msec);

	void setText(const QString& txt);

	void show();

	void show(const QPoint& pos);

	void hide();
};




QString timePointFromSeconds(int secs);




class MediaSlider : public QSlider {
	Q_OBJECT

private:
	ToolTip* m_tooltip = nullptr;
	int m_handle_width = 16;
	QWidget* m_time_point = nullptr;
	QPen m_pen = QPen( QColor(123, 0, 216), 3);
	QBrush m_brush = QBrush({ 39,39,39 });
public:
	MediaSlider(QWidget* parent = nullptr);

signals:
	void timePoint(const QString& time_point);

public:
	void setValue(int value);

private:
	int handleWidth()const { return m_handle_width; }

	QString timePointFromMouse(const QPoint& p)const;

	void leaveEvent(QEvent* e);

	void mousePressEvent(QMouseEvent* e);

	void mouseMoveEvent(QMouseEvent* e);

	void mouseReleaseEvent(QMouseEvent* e);

	void paintEvent(QPaintEvent* e);
};




class MediaButton : public PushButton {

	QIcon m_active;
	QIcon m_inactive;

	MediaButton(QWidget* parent = nullptr);

public:
	static MediaButton* skipPrevious(QWidget* parent = nullptr);

	static MediaButton* skipNext(QWidget* parent = nullptr);

	static MediaButton* equalizer(QWidget* parent = nullptr);

private:
	void paintEvent(QPaintEvent* e);
};




class PlayPauseButton : public QPushButton {

	QIcon m_pause = style()->standardPixmap(QStyle::SP_MediaPause);
	QIcon m_play = style()->standardPixmap(QStyle::SP_MediaPlay);

	QIcon m_pause_inactive = QIcon("./Icons\\MediaIcons\\pause_white.svg");
	QIcon m_pause_active = QIcon("./Icons\\MediaIcons\\pause_purple.svg");

	QIcon m_play_inactive = QIcon("./Icons\\MediaIcons\\play_arrow_white.svg");
	QIcon m_play_active = QIcon("./Icons\\MediaIcons\\play_arrow_purple.svg");

public:
	PlayPauseButton(QWidget* parent = nullptr);

	void reset();

private:
	void paintEvent(QPaintEvent* e);
};




class Song {
	
	std::filesystem::path m_path;

	QString m_track_num;
	QString m_title;
	QString m_duration;
	QString m_album;
	QString m_artist;

public:
	Song(const std::filesystem::path& file_path) {

		TagLib::FileRef file(file_path.c_str());
		auto tag = file.tag();

		if (tag == nullptr || tag->isEmpty())
			return;

		m_path = file_path;
		m_track_num = QString::number(tag->track());
		m_title = tag->title().toCString(true);
		if (m_title.isEmpty())
			m_title = file_path.stem().string().c_str();
		m_album = tag->album().toCString(true);
		m_artist = tag->artist().toCString(true);

		m_duration = timePointFromSeconds(sf::Music(file_path).getDuration().asSeconds());
	}

	Song(const QString& file_path) : Song(file_path.toStdU16String()) {}

	Song() = default;

	bool isValid()const { return m_path.empty(); }

	std::filesystem::path path()const { return m_path; }

	QString trackNumber()const { return m_track_num; }

	QString songTitle()const { return m_title; }

	QString duration()const { return m_duration; }

	QString album()const { return m_album; }

	QString artist()const { return m_artist; }

	bool exists()const { return (!m_path.empty() && std::filesystem::exists(m_path)); }
};




class SongLabel : public QTableWidgetItem {

	Song m_song;

public:
	SongLabel(const Song& song) : m_song(song), QTableWidgetItem(song.songTitle()) {}

	std::filesystem::path songPath()const { return m_song.path(); }

	Song* song() { return &m_song; }
};




class CustomDropIndicatorStyle : public QProxyStyle {
public:
	CustomDropIndicatorStyle(QStyle* style = nullptr) : QProxyStyle(style) {}

private:
	void drawPrimitive(QStyle::PrimitiveElement element, const QStyleOption* opt, QPainter* p, const QWidget* widget) const override {
		
		if (element == QStyle::PE_IndicatorItemViewItemDrop) {
			p->setPen(QPen(QColor(0,255,255), 1));
			if (!opt->rect.isNull()) 
				p->drawRect(opt->rect);		
		}
		else 
			QProxyStyle::drawPrimitive(element, opt, p, widget);
	}
};




class ScrollingLabel : public QLabel {

	QTimer m_timer;
	bool m_scroll_text = false;
	int m_txt_posx = 0;
	int m_px_length = 0;

	using QLabel::setText;

public:
	ScrollingLabel(QWidget* parent = nullptr);

	void setText(const QString& txt);

private:
	void paintEvent(QPaintEvent* e);
};




class SongList : public TableWidget {
	Q_OBJECT

private:
	int m_current_row = -1;
	int m_old_row = 0;

	QIcon m_sound_icon = QIcon("./Icons\\MediaIcons\\volume_down.svg");
	QIcon m_no_sound_icon = QIcon("./Icons\\MediaIcons\\volume_mute.svg");

	const QString m_format = "application/x-qabstractitemmodeldatalist";

	QAction* m_remove_act = nullptr;

public:
	SongList(QWidget* parent = nullptr);

signals:
	void songSelected(Song* song, bool fade_in = true);

private: 
signals:
	void rowDoubleClicked(int row);

	void playNextSong();

public:
	static bool isAudioFile(const QString& file) {

		auto ext = QFileInfo(file).suffix();
		if (ext == "mp3" || ext == "wav" || ext == "flac")
			return true;

		return false;
	}

	static bool isAudioFile(const std::filesystem::path& file) {

		auto ext = file.extension();
		if (ext == ".mp3" || ext == ".wav" || ext == ".flac")
			return true;

		return false;
	}

	bool empty()const { return (this->rowCount() == 0); }

	void selectFirstSong();

	Song* songAt(int row);

	void addSong(const Song& song);

	void insertSong(const Song& song, int row);

	void removeSong(int row);

	bool previousSong() {
		if (m_current_row - 1 < 0) {
			if (!empty())
				item(m_current_row, 0)->setIcon(QIcon());
			return false;
		}
		emit rowDoubleClicked(m_current_row - 1);
		return true;
	}

	bool nextSong() {
		if (m_current_row + 1 >= this->rowCount()) {
			if (!empty())
				item(m_current_row, 0)->setIcon(QIcon());
			return false;
		}
		emit playNextSong();
		return true;
	}

	void onPlay() {
		if (item(m_current_row, 0))
			item(m_current_row, 0)->setIcon(m_sound_icon);
	}

	void onPause() {
		if (item(m_current_row, 0))
			item(m_current_row, 0)->setIcon(m_no_sound_icon);
	}

private:
	static bool mimeHasAudio(const QMimeData* mime);

	void moveRow(int row, int new_row);

	void showContextMenu(const QPoint& pos);

	void dragEnterEvent(QDragEnterEvent* e)override;

	void dragMoveEvent(QDragMoveEvent* e)override;

	void dropEvent(QDropEvent* e)override;

	void mousePressEvent(QMouseEvent* e)override;

	void mouseDoubleClickEvent(QMouseEvent* e)override;

	//QStringList mimeTypes() const { return { m_format, "application/x-qt-windows-mime" }; }
};




class VolumeControl : public QWidget {

	QImage m_volume = QImage("./Icons\\MediaIcons\\volume_up.svg");

	QLabel* m_label = nullptr;
	Slider* m_slider = nullptr;
	QWidget* m_handle;

	std::unique_ptr<ToolTip> m_tooltip;

public:
	VolumeControl(QWidget* parent = nullptr);

	Slider* slider()const { return m_slider; }

private:
	QPoint tooltipPos()const;

	bool eventFilter(QObject* obj, QEvent* e);
};




class DecibelSlider : public QSlider {

	bool m_mirrored = false;
	std::unique_ptr<ToolTip> m_tooltip;

public:
	DecibelSlider(QWidget* parent = nullptr);

	bool isMirrored()const { return m_mirrored; }

	void setMirrored(bool enable) { m_mirrored = enable; update(); }

	float currentDecibel()const { return 3 * sliderPosition() / 10.0f; }

	void setCurrentDecibel(float dB) { setSliderPosition(dB * 10.0f / 3); }

private:
	bool event(QEvent* e)override;

	void showToolTip();

	void mouseMoveEvent(QMouseEvent* e)override;

	void paintEvent(QPaintEvent* e)override;

	void wheelEvent(QWheelEvent* e)override;
};




class Equalizer {

	class BiquadFilter {
		float m_frequency = 0;
		float m_Q = 0.7071;
		int m_sample_rate = 44100;
		float m_db_gain = 0.0f;
		float m_b0 = 0.0f;
		float m_b1 = 0.0f;
		float m_b2 = 0.0f;
		float m_a1 = 0.0f;
		float m_a2 = 0.0f;

		float v1 = 0.0f;
		float v2 = 0.0f;

		void computeCoefficients();

	public:
		BiquadFilter(float frequency, float db_gain, int sample_rate = 44100);

		void setDBGain(float db_gain);

		float dbGain()const { return m_db_gain; }

		void setSampleRate(int sample_rate);

		int sampleRate()const { return m_sample_rate; }

		float process(float sample);
	};

	int m_sample_rate = 44100;

	static const int filter_count = 10;

public:
	enum class Frequency {
		_31 = 0,
		_62,
		_125,
		_250,
		_500,
		_1000,
		_2000,
		_4000,
		_8000,
		_16000
	};

private:
	std::array<std::unique_ptr<BiquadFilter>, filter_count> m_left_filters;
	std::array<std::unique_ptr<BiquadFilter>, filter_count> m_right_filters;

	float m_pre_amp_gain_dB = 0.0f;
	float m_pre_amp_multiplier = 1.0;

public:

	Equalizer();

	int bandCount()const { return filter_count; }

	float preampGain()const { return m_pre_amp_gain_dB; }

	void setPreAmpGain(float gain_db) {
		m_pre_amp_multiplier = powf(10, (m_pre_amp_gain_dB = gain_db) / 20);
	}

	float decibelGain(Frequency frequency)const { return m_left_filters[int(frequency)]->dbGain(); }

	void setDecibelGain(Frequency frequency, float dB_gain) {
		m_left_filters[int(frequency)]->setDBGain(dB_gain);
		m_right_filters[int(frequency)]->setDBGain(dB_gain);
	}

	void processSamples(int16_t* samples, size_t size, int channel_count, int sample_rate = 44100);

	void reset();
};


struct VericalLabel : QLabel {

	VericalLabel(const QString& txt, QWidget* parent = nullptr) : QLabel(txt, parent) {
		resize(height(), width());
	}

private:
	void paintEvent(QPaintEvent* e) override;
};


//needs music player
class MediaPlayer;

class EqualizerDialog : public Dialog {

	CheckBox* m_enable_equalizer_cb = nullptr;
	CheckBox* m_eanable_mono_cb = nullptr;

	MediaPlayer* m_media_player = nullptr;
	Equalizer* m_equalizer = nullptr;
	DecibelSlider* m_preamp = nullptr;
	std::array<DecibelSlider*, 10> m_frequencies = { nullptr };

public:
	EqualizerDialog(MediaPlayer& player, QWidget* parent = nullptr);
};





class MediaPlayer : public sf::Music {

	QTimer m_timer;
	float m_volume = 100.0;
	float m_delta = 0.0;
	QMetaObject::Connection m_connection;
	Chunk m_chunk;
	Equalizer m_eq;
	bool m_eq_enabled = true;
	bool m_mono_playback = false;
	std::vector<int16_t> m_samples;

	using sf::Music::setVolume;

public:
	Equalizer& equalizer() { return m_eq; }

	void setVolume(float volume) {
		sf::Music::setVolume(m_volume = volume);
	}

	bool isEqualizerEnabled()const { return m_eq_enabled; }

	void enableEqualizer(bool enable) { m_eq_enabled = enable; }

	bool isPlaybackMono()const { return m_mono_playback; }

	void enableMonoPlayback(bool enable) { m_mono_playback = enable; }

	void playFadeIn(uint32_t duration_ms = 2'000);

	void pauseFadeOut(uint32_t duration_ms = 2'000);

	Chunk& chunk() { return m_chunk; }

private:
	void fadeIn();

	void fadeOut();

public:
	bool onGetData(Chunk& data)override;
};





class SpectralBarChart : public QChart {

	QBarSeries* m_bar_series = nullptr;
	QBarSet m_set = QBarSet("");
	ComplexVectorf m_left_vec;
	ComplexVectorf m_right_vec;

public:
	SpectralBarChart(QGraphicsItem* parent = nullptr);

	void drawChart(const sf::Music::Chunk& chunk, int sample_offset, int channels);

	void resetChart();

private:
	void setData(const ComplexVectorf& fft, uint32_t sample_rate = 44100);

	void setData(const ComplexVectorf& left_fft, const ComplexVectorf& right_fft, uint32_t sample_rate = 44100);
};





class MediaPlayerDialog : public Dialog {
	Q_OBJECT

private:
	MediaSlider* m_progress_slider = nullptr;
	PlayPauseButton* m_play_pause_pb = nullptr;
	MediaButton* m_previous_pb = nullptr;
	MediaButton* m_next_pb = nullptr;
	bool m_slider_pressed = false;
	bool m_resume_playing = false;

	VolumeControl* m_volume_control = nullptr;
	QLabel* m_time_point = nullptr;

	SongList* m_song_list = nullptr;
	Song* m_current_song = nullptr;
	ScrollingLabel* m_current_song_label = nullptr;

	MediaPlayer m_music_player;
	SpectralBarChart* m_chart = nullptr;
	const int update_interval = 25;//ms

	MediaButton* m_eq_pb = nullptr;
	std::unique_ptr<EqualizerDialog> m_eqd;

	std::atomic<std::thread::id> m_thread_id;

public:
	MediaPlayerDialog(QWidget* widget = nullptr);

private:
signals:
	void playMethod();

	void pauseMethod();

	void stopMethod();

private:
	void closeEvent(QCloseEvent* e)override;

	void showEQDialog();

	void songSelected(Song* song, bool fade_in = true);

	void addMediaSlider();

	void addMediaButtons();

	void onPlay(bool fade_in = true);
};