/* ------------------------------------------------------------
name: "Fusee"
Code generated with Faust 2.94.1 (https://faust.grame.fr)
Compilation options: -a /tmp/tmp.K7zwC6P5pl -lang cpp -fpga-mem-th 4 -ct 1 -cn FaustFusee -scn FaustBase -es 1 -mcd 16 -mdd 1024 -mdy 33 -double -ftz 0
------------------------------------------------------------ */

#ifndef  __FaustFusee_H__
#define  __FaustFusee_H__

#ifndef FAUSTFLOAT
#define FAUSTFLOAT float
#endif 

/* link with : "" */
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <math.h>
#ifndef FAUST_INT_WRAP
#define FAUST_INT_WRAP
inline int faust_wrap_add(int a, int b) { return int((unsigned int)a + (unsigned int)b); }
inline int faust_wrap_sub(int a, int b) { return int((unsigned int)a - (unsigned int)b); }
inline int faust_wrap_mul(int a, int b) { return int((unsigned int)a * (unsigned int)b); }
#endif


#ifndef FAUSTCLASS 
#define FAUSTCLASS FaustFusee
#endif

#ifdef __APPLE__ 
#define exp10f __exp10f
#define exp10 __exp10
#endif

#if defined(_WIN32)
#define RESTRICT __restrict
#else
#define RESTRICT __restrict__
#endif

static double FaustFusee_faustpower2_f(double value_f) {
	return value_f * value_f;
}

class FaustFusee : public FaustBase {
	
 private:
	
	int fSampleRate;
	double fConst0;
	double fConst1;
	double fConst2;
	double fConst3;
	double fConst4;
	double fRec1[2];
	double fRec2[2];
	FAUSTFLOAT fEntry0;
	int iVec0[2];
	double fConst5;
	double fRec3[2];
	int iVec1[2];
	double fRec4[2];
	int iVec2[2];
	double fRec5[2];
	FAUSTFLOAT fCheckbox0;
	double fVec3[2];
	double fRec6[2];
	double fConst6;
	double fVec4[2];
	double fConst7;
	double fRec0[2];
	FAUSTFLOAT fHslider0;
	double fVec5[2];
	double fRec7[2];
	
 public:
	FaustFusee() {
	}
	
	FaustFusee(const FaustFusee&) = default;
	
	virtual ~FaustFusee() = default;
	
	FaustFusee& operator=(const FaustFusee&) = default;
	
	void metadata(Meta* m) { 
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/version", "1.23.9");
		m->declare("compile_options", "-a /tmp/tmp.K7zwC6P5pl -lang cpp -fpga-mem-th 4 -ct 1 -cn FaustFusee -scn FaustBase -es 1 -mcd 16 -mdd 1024 -mdy 33 -double -ftz 0");
		m->declare("description", "Filtre, saturation (Boost) et volume du synthe Fusee");
		m->declare("filename", "fusee.dsp");
		m->declare("filters.lib/dcblockerat:author", "Julius O. Smith III");
		m->declare("filters.lib/dcblockerat:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/dcblockerat:license", "LicenseRef-STK-4.3");
		m->declare("filters.lib/name", "Faust Filters Library");
		m->declare("filters.lib/pole:author", "Julius O. Smith III");
		m->declare("filters.lib/pole:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/pole:license", "LicenseRef-STK-4.3");
		m->declare("filters.lib/version", "1.13.6");
		m->declare("filters.lib/zero:author", "Julius O. Smith III");
		m->declare("filters.lib/zero:copyright", "Copyright (C) 2003-2019 by Julius O. Smith III <jos@ccrma.stanford.edu>");
		m->declare("filters.lib/zero:license", "LicenseRef-STK-4.3");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LicenseRef-LGPL-2.1-or-later-with-Faust-exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.9.5");
		m->declare("name", "Fusee");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.2");
		m->declare("signals.lib/name", "Faust Routing Library");
		m->declare("signals.lib/version", "1.8.2");
	}

	virtual int getNumInputs() {
		return 4;
	}
	virtual int getNumOutputs() {
		return 1;
	}
	
	static void classInit(int sample_rate) {
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		fConst0 = std::min<double>(1.92e+05, std::max<double>(5e+01, static_cast<double>(fSampleRate)));
		fConst1 = 37.69911184307752 / fConst0;
		fConst2 = 1.0 / (fConst1 + 1.0);
		fConst3 = 3.141592653589793 / fConst0;
		fConst4 = 0.42 * fConst0;
		fConst5 = 1.0 - 44.1 / fConst0;
		fConst6 = tanh(0.35);
		fConst7 = 1.0 - fConst1;
	}
	
	virtual void instanceResetUserInterface() {
		fEntry0 = static_cast<FAUSTFLOAT>(0.0);
		fCheckbox0 = static_cast<FAUSTFLOAT>(0.0);
		fHslider0 = static_cast<FAUSTFLOAT>(-6.0);
	}
	
	virtual void instanceClear() {
		for (int l0 = 0; l0 < 2; l0 = faust_wrap_add(l0, 1)) {
			fRec1[l0] = 0.0;
		}
		for (int l1 = 0; l1 < 2; l1 = faust_wrap_add(l1, 1)) {
			fRec2[l1] = 0.0;
		}
		for (int l2 = 0; l2 < 2; l2 = faust_wrap_add(l2, 1)) {
			iVec0[l2] = 0;
		}
		for (int l3 = 0; l3 < 2; l3 = faust_wrap_add(l3, 1)) {
			fRec3[l3] = 0.0;
		}
		for (int l4 = 0; l4 < 2; l4 = faust_wrap_add(l4, 1)) {
			iVec1[l4] = 0;
		}
		for (int l5 = 0; l5 < 2; l5 = faust_wrap_add(l5, 1)) {
			fRec4[l5] = 0.0;
		}
		for (int l6 = 0; l6 < 2; l6 = faust_wrap_add(l6, 1)) {
			iVec2[l6] = 0;
		}
		for (int l7 = 0; l7 < 2; l7 = faust_wrap_add(l7, 1)) {
			fRec5[l7] = 0.0;
		}
		for (int l8 = 0; l8 < 2; l8 = faust_wrap_add(l8, 1)) {
			fVec3[l8] = 0.0;
		}
		for (int l9 = 0; l9 < 2; l9 = faust_wrap_add(l9, 1)) {
			fRec6[l9] = 0.0;
		}
		for (int l10 = 0; l10 < 2; l10 = faust_wrap_add(l10, 1)) {
			fVec4[l10] = 0.0;
		}
		for (int l11 = 0; l11 < 2; l11 = faust_wrap_add(l11, 1)) {
			fRec0[l11] = 0.0;
		}
		for (int l12 = 0; l12 < 2; l12 = faust_wrap_add(l12, 1)) {
			fVec5[l12] = 0.0;
		}
		for (int l13 = 0; l13 < 2; l13 = faust_wrap_add(l13, 1)) {
			fRec7[l13] = 0.0;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual FaustFusee* clone() {
		return new FaustFusee(*this);
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("Fusee");
		ui_interface->addCheckButton("boost", &fCheckbox0);
		ui_interface->addNumEntry("type", &fEntry0, FAUSTFLOAT(0.0), FAUSTFLOAT(0.0), FAUSTFLOAT(2.0), FAUSTFLOAT(1.0));
		ui_interface->addHorizontalSlider("volume", &fHslider0, FAUSTFLOAT(-6.0), FAUSTFLOAT(-6e+01), FAUSTFLOAT(6.0), FAUSTFLOAT(0.1));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT** RESTRICT inputs, FAUSTFLOAT** RESTRICT outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* input2 = inputs[2];
		FAUSTFLOAT* input3 = inputs[3];
		FAUSTFLOAT* output0 = outputs[0];
		double fSlow0 = static_cast<double>(fEntry0);
		int iSlow1 = fSlow0 == 0.0;
		double fSlow2 = static_cast<double>(iSlow1);
		int iSlow3 = fSlow0 == 1.0;
		double fSlow4 = static_cast<double>(iSlow3);
		int iSlow5 = fSlow0 == 2.0;
		double fSlow6 = static_cast<double>(iSlow5);
		double fSlow7 = static_cast<double>(fCheckbox0);
		double fSlow8 = 1.0 - fSlow7;
		double fSlow9 = std::pow(1e+01, 0.05 * static_cast<double>(fHslider0));
		for (int i0 = 0; i0 < count; i0 = faust_wrap_add(i0, 1)) {
			double fTemp0 = std::tan(fConst3 * std::min<double>(static_cast<double>(input1[i0]), fConst4));
			double fTemp1 = fTemp0 + 2.0 + static_cast<double>(input2[i0]) * (-2.04 + 0.5 * std::min<double>(FaustFusee_faustpower2_f(fRec1[1]), 6.0));
			double fTemp2 = static_cast<double>(input0[i0]) - (fRec1[1] * fTemp1 + fRec2[1]);
			double fTemp3 = 1.0 + fTemp0 * fTemp1;
			double fTemp4 = fRec1[1] + fTemp0 * fTemp2 / fTemp3;
			fRec1[0] = 2.0 * fTemp4 - fRec1[1];
			double fTemp5 = fRec2[1] + fTemp0 * fTemp4;
			fRec2[0] = 2.0 * fTemp5 - fRec2[1];
			iVec0[0] = iSlow1;
			fRec3[0] = fConst5 * (std::min<double>(1.7976931348623157e+308, static_cast<double>(faust_wrap_sub(iVec0[1], iSlow1))) + fRec3[1]);
			iVec1[0] = iSlow3;
			fRec4[0] = fConst5 * (std::min<double>(1.7976931348623157e+308, static_cast<double>(faust_wrap_sub(iVec1[1], iSlow3))) + fRec4[1]);
			iVec2[0] = iSlow5;
			fRec5[0] = fConst5 * (std::min<double>(1.7976931348623157e+308, static_cast<double>(faust_wrap_sub(iVec2[1], iSlow5))) + fRec5[1]);
			double fTemp6 = fTemp5 * (fSlow2 + fRec3[0]) + 1.4 * fTemp4 * (fSlow4 + fRec4[0]) + fTemp2 * (fSlow6 + fRec5[0]) / fTemp3;
			fVec3[0] = fSlow7;
			fRec6[0] = fConst5 * (std::min<double>(1.7976931348623157e+308, fVec3[1] - fSlow7) + fRec6[1]);
			double fTemp7 = fTemp6 * (fSlow8 - fRec6[0]) + 0.72 * (fSlow7 + fRec6[0]) * (tanh(0.35 + 5.0 * fTemp6) - fConst6);
			fVec4[0] = fTemp7;
			fRec0[0] = fConst2 * (fTemp7 - fVec4[1] + fConst7 * fRec0[1]);
			fVec5[0] = fSlow9;
			fRec7[0] = fConst5 * (std::min<double>(1.7976931348623157e+308, fVec5[1] - fSlow9) + fRec7[1]);
			output0[i0] = static_cast<FAUSTFLOAT>(0.6 * static_cast<double>(input3[i0]) * fRec0[0] * (fSlow9 + fRec7[0]));
			fRec1[1] = fRec1[0];
			fRec2[1] = fRec2[0];
			iVec0[1] = iVec0[0];
			fRec3[1] = fRec3[0];
			iVec1[1] = iVec1[0];
			fRec4[1] = fRec4[0];
			iVec2[1] = iVec2[0];
			fRec5[1] = fRec5[0];
			fVec3[1] = fVec3[0];
			fRec6[1] = fRec6[0];
			fVec4[1] = fVec4[0];
			fRec0[1] = fRec0[0];
			fVec5[1] = fVec5[0];
			fRec7[1] = fRec7[0];
		}
	}

};

#endif
