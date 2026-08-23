#pragma once
#include "RawImage.h"
#include "qhyccd.h"
#include "ASICamera2.h"
#include "EFW_filter.h"
#include<any>


enum class CameraType {
	generic,
	qhy,
	zwo
};



struct CameraID {
	std::string name;
	CameraType type = CameraType::generic;
	std::any id;

	bool operator==(const CameraID& other) const;

	bool isConnected()const;
};




enum class CFWType {
	generic,
	qhy,
	zwo
};



struct FilterWheelID {

	CFWType type = CFWType::generic;
	std::any id;
	std::string name;

	bool operator==(const FilterWheelID& other) const;

	bool isConnected()const;
};



struct Range {
	uint32_t min = 0;
	uint32_t max = 100;
};

enum class BinMode {
	_1x1 = 1,
	_2x2,
	_3x3,
	_4x4
};

enum class Control {
	gain = 0,
	offset,
	usb_limit,
	exposure_length, //us
	target_temp, 
	cooler_temp, //current temp // actual_temp_float * 10
	target_pwr, //0 - 100
	current_pwr,
	exposure_length_ms,
	exposure_length_s
};

class CameraBase {

public:
	struct Info {
		std::string name = "Generic Camera";
		bool is_color = false;
		bool has_cooler = false;
		uint32_t width = 100; //px
		uint32_t height = 100; //px
		uint32_t bpp = 8;
		double pixel_width = 2.4; //um
		double pixel_height = 2.4; //um
		Range exposure = Range(69, 3'600'000'000); //micro seconds
		Range gain;
		Range offset;
		BinMode max_bin = BinMode::_1x1;
		int readout_mode_count = 1;
	};

private:
	uint32_t m_gain = 10;
	uint32_t m_offset = 10;
	uint32_t m_exp_length = 5'000'000;//us
	uint32_t m_usb_limit = 30;
	BinMode m_bin_mode = BinMode::_1x1;

protected:
	Info m_info;
	CameraType m_type = CameraType::generic;

	CameraBase(CameraType type) : m_type(type) {}

public:
	static std::unique_ptr<CameraBase> openCamera(const CameraID& id);

	const Info& info()const { return m_info; }

	virtual bool isConnected()const { return true; }

	virtual bool isSame(const CameraID& cid)const { return (m_type == CameraType::generic); }

	virtual int64_t controlValue(Control control)const;

	virtual void setControlValue(Control control, int64_t value);

	virtual void setBinMode(BinMode bin_mode) { m_bin_mode = bin_mode; }

	virtual bool startExposure() { return true; }

	virtual void stopExposure() {}

	//load from image file?!
	virtual bool getImageData(RawImage& img) { img = RawImage(100,100,1, RawImage::Bitdepth::_8bit); return true; }
};


class FilterWheelBase {

	int m_current_slot = 0;
	
protected:
	CFWType m_type = CFWType::generic;
	std::string m_name = "Generic Filter Wheel";
	int m_slot_count = 7;


	FilterWheelBase(CFWType type) : m_type(type) {}

public:
	std::string name()const { return m_name; }

	virtual bool isConnected()const { return true; }

	int slotCount()const { return m_slot_count; }

	virtual void gotoSlot(int slot_num) {}

	virtual int currentSlot()const { return 0; }
};



namespace qhy {

	typedef std::array<char, 32> ID;

	bool isSameID(const ID& a, const ID& b);

	CameraID getCameraID(uint32_t index);

	std::vector<FilterWheelID> getFilterWheelIDs();

	bool isCameraConnected(ID id);

	bool isFilterWheelConnected(ID id);


	/*class Camera {

	public:
		struct Info {
			ID id = { 0 };
			double chip_width = 0;
			double chip_height = 0;
			uint32_t image_width = 0;
			uint32_t image_height = 0;
			double pixel_width = 0;
			double pixel_height = 0;
			uint32_t bpp = 8;
			bool is_color = false;
			bool has_cooler = false;
		};

	private:
		qhyccd_handle* m_camera = nullptr;
		std::string m_name;
		Info m_info;

	public:
		Camera(ID id);

		qhyccd_handle* camera()const { return m_camera; }

		ID id()const { return m_info.id; }

		const Info& info()const { return m_info; }

		std::string name()const { return m_name; }

		uint32_t maxBinSupported();

		void setBinMode(uint32_t bin);

		bool getImageData(RawImage& img);
	};*/

	class Camera : public CameraBase {

		qhyccd_handle* m_camera = nullptr;
		ID m_id;

	public:
		Camera(ID id);

		bool isConnected()const { return qhy::isCameraConnected(m_id); }

		bool isSame(const CameraID& cid)const override;

		int64_t controlValue(Control control)const override;

		void setControlValue(Control control, int64_t value)override;

		//go to const
		void setBinMode(BinMode bin_mode)override;

		bool startExposure()override { return (ExpQHYCCDSingleFrame(m_camera) == QHYCCD_SUCCESS); }

		void stopExposure()override { CancelQHYCCDExposingAndReadout(m_camera); }

		bool getImageData(RawImage& img)override;
	};

	class FilterWheel : public FilterWheelBase {

		qhyccd_handle* m_camera = nullptr;
		ID m_id;

	public:
		FilterWheel(ID id);

		bool isConnected()const override { return qhy::isFilterWheelConnected(m_id); }

		ID id()const { return m_id; }

		void gotoSlot(int slot_num)override;

		int currentSlot()const override { return GetQHYCCDParam(m_camera, CONTROL_CFWPORT); }
	};
}




namespace zwo {

	bool isSameID(const ASI_SN& a, const ASI_SN& b);

	bool isSameID(const EFW_SN& a, const EFW_SN& b);

	CameraID getCameraID(uint32_t index);

	FilterWheelID getFilterWheelID(uint32_t index);

	bool isCameraConnected(ASI_SN sn);

	bool isFilterWheelConnected(EFW_SN id);


	/*class Camera {

		ASI_CAMERA_INFO m_info;
		ASI_SN m_serial_num = { 0 };

	public:
		Camera(ASI_SN sn);

		int camera()const { return m_info.CameraID; }

		const ASI_CAMERA_INFO& info()const { return m_info; }

		ASI_SN id()const { return m_serial_num; }

		void setBinMode(uint32_t bin);

		uint32_t maxBinSupported()const;

		bool getImageData(RawImage& img);
	};*/

	class Camera : public CameraBase {

		int m_camera = -1;
		ASI_SN m_id = { 0 };
	public:
		Camera(ASI_SN id);

		bool isConnected()const { return zwo::isCameraConnected(m_id); }

		bool isSame(const CameraID& cid)const override;

		int64_t controlValue(Control control)const override;

		void setControlValue(Control control, int64_t value)override;

		void setBinMode(BinMode bin_mode)override;

		bool startExposure()override { return (ASIStartExposure(m_camera, ASI_FALSE) == ASI_SUCCESS); }

		void stopExposure()override { ASIStopExposure(m_camera); }

		bool getImageData(RawImage& img)override;
	};

	class FilterWheel {

		EFW_INFO m_info;
		EFW_SN m_serial_num = { 0 };

	public:
		FilterWheel(EFW_SN sn);

		EFW_SN id()const { return m_serial_num; }

		std::string name()const { return m_info.Name; }

		int slotCount()const { return m_info.slotNum; }

		void gotoSlot(int slot_num) { EFWSetPosition(m_info.ID, slot_num); }

		int currentSlot()const;
	};
}





/*class Camera {
	


private:
	CameraType m_type = CameraType::generic;

	std::unique_ptr<qhy::Camera> m_qhy_camera;
	std::unique_ptr<zwo::Camera> m_zwo_camera;

public:
	Camera(const CameraID& camera_id);

	bool isConnected()const;

	bool isSame(const CameraID& cid)const;

	CameraType type()const { return m_type; }

	//can be stored in common CameraInfo struct
	std::string name()const;

	bool isColor()const;

	uint32_t width()const;

	uint32_t height()const;

	double pixelWidth()const;

	double pixelHeight()const;
	//

	uint32_t gain()const;

	void setGain(uint32_t gain);

	uint32_t offset()const;

	void setOffset(uint32_t offset);

	uint32_t usbLimit()const;

	//
	Range exposureLengthRange()const;

	Range gainRange()const;

	Range offsetRange()const;

	//Range usbLimitRange()const;


	double minimumExposureLength_s()const;

	double maximumExposureLength_s()const;
	//


	uint32_t exposureLength_ms()const;

	uint32_t exposureLength_s()const;

	void setExposureLength_ms(uint32_t msec);

	void setExposureLength_s(uint32_t sec);

	//
	bool hasCooler()const;
	//

	float currentCoolerPower()const;

	void setCoolerPower(float percentage);

	float currentTemperature()const;

	void setCoolerTemperature(float celsius);

	void setBinMode(BinMode bin_mode);

	BinMode maxBinSupported()const;

	bool startExposure();

	void stopExposure();

	bool getImageData(RawImage& img);
};*/




class FilterWheel {

private:
	CFWType m_type = CFWType::generic;

	std::unique_ptr<qhy::FilterWheel> m_qhy_fw;
	std::unique_ptr<zwo::FilterWheel> m_zwo_fw;

public:

	FilterWheel(FilterWheelID fid);

	CFWType type()const { return m_type; }

	bool isConnected();

	bool isSame(const FilterWheelID& fid)const;

	std::string name()const;

	int slotCount()const;

	void moveToSlot(int slot_num);
};