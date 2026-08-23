#include "pch.h"
#include "UndoCommand.h"

template<typename T>
void IndexedTempFolder::writeTempFits(const Image<T>& src, std::filesystem::path file_name, uint32_t index) {

	FITS fits;
	auto path = folderPath().append(file_name.concat("_temp").string());
	fits.create(path);
	fits.write(src, src.type());
	m_pv.insert(m_pv.begin() + index, path += ".fits");
}
template void IndexedTempFolder::writeTempFits(const Image8&, std::filesystem::path, uint32_t);
template void IndexedTempFolder::writeTempFits(const Image16&, std::filesystem::path, uint32_t);
template void IndexedTempFolder::writeTempFits(const Image32&, std::filesystem::path, uint32_t);

template<typename T>
void IndexedTempFolder::readTempFits(Image<T>& src, uint32_t index) {

	if (index >= m_pv.size())
		return;

	FITS fits(m_pv[index]);
	fits.read(src);
}
template void IndexedTempFolder::readTempFits(Image8&, uint32_t);
template void IndexedTempFolder::readTempFits(Image16&, uint32_t);
template void IndexedTempFolder::readTempFits(Image32&, uint32_t);





template<typename T>
UndoCommand<T>::UndoCommand(Image<T>& image) : m_img(&image) {

	std::srand(std::time(0));
	m_temp = std::make_unique<IndexedTempFolder>("ApplyStackTemp" + std::to_string(std::rand()));
}

template<typename T>
QString UndoCommand<T>::redoProcess()const {

	if (m_index < m_processes.size())
		return m_processes[m_index];
	else
		return "unavailable";
}

template<typename T>
QString UndoCommand<T>::undoProcess()const {

	if (m_index - 1 >= 0)
		return m_processes[m_index - 1];
	else
		return "unavailable";
}

template<typename T>
void UndoCommand<T>::saveState(const QString& process) {

	for (int i = m_index; i < m_temp->filePaths().size(); ++i)
		m_temp->removeFile(i);

	m_processes.erase(m_processes.begin() + m_index, m_processes.end());

	auto str = "ApplyStackImage" + std::to_string(m_index);

	m_temp->writeTempFits(*m_img, str, m_index);
	m_processes.insert(m_processes.begin() + m_index, process);
	m_index++;
}

template<typename T>
void UndoCommand<T>::redo() {

	auto str = "ApplyStackImage" + std::to_string(m_index);

	m_temp->writeTempFits(*m_img, str, m_index);
	m_temp->readTempFits(*m_img, ++m_index);
	m_temp->removeFile(m_index);

	if (m_index == m_temp->filePaths().size())
		emit m_signals->end();
	else 
		emit m_signals->between();
}

template<typename T>
void UndoCommand<T>::undo() {

	auto str = "ApplyStackImage" + std::to_string(m_index);

	m_temp->writeTempFits(*m_img, str, m_index);
	m_temp->readTempFits(*m_img, --m_index);
	m_temp->removeFile(m_index);

	if (m_index == 0)
		emit m_signals->begin();
	else
		emit m_signals->between();
}

template<typename T>
void UndoCommand<T>::clear() {

	for (int i = 0; i < m_temp->filePaths().size(); ++i)
		m_temp->removeFile(i);

	m_processes.clear();
	m_index = 0;
}

template class UndoCommand<uint8_t>;
template class UndoCommand<uint16_t>;
template class UndoCommand<float>;