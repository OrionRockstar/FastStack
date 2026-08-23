#pragma once
#include <qundostack>
#include "Image.h"

class IndexedTempFolder {
	std::filesystem::path m_temp_path = std::filesystem::temp_directory_path();
	PathVector m_pv;

public:
	IndexedTempFolder(const std::string& forlder_name) {

		m_temp_path.append(forlder_name);

		if (std::filesystem::exists(m_temp_path))
			std::filesystem::remove_all(m_temp_path);

		std::filesystem::create_directory(m_temp_path);
	}

	~IndexedTempFolder() {
		if (std::filesystem::exists(m_temp_path))
			std::filesystem::remove_all(m_temp_path);
	}

	std::filesystem::path folderPath() const { return m_temp_path; }

	const PathVector& filePaths()const { return m_pv; }

	void removeFile(uint32_t index) {

		if (index >= m_pv.size())
			return;

		std::filesystem::remove(m_pv[index]);
		m_pv.erase(m_pv.begin() + index);
	}

	template<typename T>
	void writeTempFits(const Image<T>& src, std::filesystem::path file_name, uint32_t index);

	template<typename T>
	void readTempFits(Image<T>& src, uint32_t index);
};





class SignalObject : public QObject {
	Q_OBJECT

public:
signals:
	void begin();

	void end();

	void between();
};





template<typename T>
class UndoCommand {

	std::unique_ptr<SignalObject> m_signals = std::make_unique<SignalObject>();
	std::unique_ptr<IndexedTempFolder> m_temp;
	std::vector<QString> m_processes;
	int m_index = 0;
	Image<T>* m_img = nullptr;

public:
	UndoCommand(Image<T>& image);

	SignalObject* signalObject()const { return m_signals.get(); }

	QString redoProcess()const;

	QString undoProcess()const;

	void saveState(const QString& process);

	void redo();

	void undo();

	void clear();
};