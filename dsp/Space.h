// Generato da tools/genexpr2cpp.js a partire da space.genexpr: non modificare a mano.
#pragma once
#include "genrt.h"

class Space
{
public:
	enum Param { p_rom, p_siz, p_rgt, p_wid, p_olv, numParams };
	static constexpr int numIns = 2, numOuts = 2;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_rom: m_rom = gen::clamp(v, -1e30, 1e30); break;
			case p_siz: m_siz = gen::clamp(v, -1e30, 1e30); break;
			case p_rgt: m_rgt = gen::clamp(v, -1e30, 1e30); break;
			case p_wid: m_wid = gen::clamp(v, -1e30, 1e30); break;
			case p_olv: m_olv = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_hl = 0.0;
		m_f1 = 0.0;
		m_f2 = 0.0;
		m_f3 = 0.0;
		m_f4 = 0.0;
		m_ef = 0.0;
		m_es = 0.0;
		m_hd = 0.0;
		m_gn = 0.0;
		m_sm = 0.3;
		m_sz = 0.4;
		m_sw = 0.1;
		m_og = 1.0;
		m_qt = 0.0;
		m_a1.clear();
		m_a2.clear();
		m_r1.clear();
		m_r2.clear();
		m_r3.clear();
		m_r4.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1];
		double v_out1 = 0.0, v_out2 = 0.0;
		double v_ms = 0.0, v_m = 0.0, v_wl = 0.0, v_wr = 0.0, v_x = 0.0, v_ax = 0.0, v_tg = 0.0, v_d1 = 0.0, v_q1 = 0.0, v_d2 = 0.0;
		double v_q2 = 0.0, v_zz = 0.0, v_rt = 0.0, v_t1 = 0.0, v_t2 = 0.0, v_t3 = 0.0, v_t4 = 0.0, v_g1 = 0.0, v_g2 = 0.0, v_g3 = 0.0;
		double v_g4 = 0.0, v_hh = 0.0, v_mi = 0.0, v_sd = 0.0, v_l = 0.0, v_r = 0.0, v_al = 0.0, v_ar = 0.0;
		m_a1.step();
		m_a2.step();
		m_r1.step();
		m_r2.step();
		m_r3.step();
		m_r4.step();
		v_ms = (sr * 0.001);
		m_sm = (m_sm + ((m_rom - m_sm) * 0.001));
		m_sz = (m_sz + ((m_siz - m_sz) * 0.0005));
		m_sw = (m_sw + ((m_wid - m_sw) * 0.001));
		m_og = (m_og + ((gen::dbtoa(m_olv) - m_og) * 0.002));
		v_m = ((v_in1 + v_in2) * 0.5);
		v_wl = 0.0;
		v_wr = 0.0;
		if (gen::abs(v_m) > 0.000001) {
			m_qt = 0.0;
		}
		if ((m_qt < 200000.0) && (m_sm > 0.0001)) {
			m_qt = (m_qt + 1.0);
			m_hl = gen::fixdenorm((m_hl + ((v_m - m_hl) * (1.0 - gen::exp(gen::div(((-6.283185307179586) * 180.0), sr))))));
			v_x = (v_m - m_hl);
			v_ax = gen::abs(v_x);
			m_ef = gen::max(v_ax, (m_ef * gen::exp(gen::div((-1.0), (3.0 * v_ms)))));
			m_es = (m_es + ((m_ef - m_es) * (1.0 - gen::exp(gen::div((-1.0), (25.0 * v_ms))))));
			if (m_ef > ((m_es * 1.6) + 0.002)) {
				m_hd = (m_rgt * v_ms);
			}
			m_hd = gen::max(0.0, (m_hd - 1.0));
			v_tg = 0.0;
			if ((m_hd > 0.0) || (m_rgt > 1500.0)) {
				v_tg = 1.0;
			}
			if (v_tg > m_gn) {
				m_gn = gen::min(1.0, (m_gn + gen::div(1.0, (1.5 * v_ms))));
			} else {
				m_gn = gen::max(0.0, (m_gn - gen::div(1.0, (6.0 * v_ms))));
			}
			v_d1 = m_a1.read<gen::Interp::Linear>((3.1 * v_ms));
			v_q1 = (v_x - (0.6 * v_d1));
			m_a1.write(v_q1);
			v_q1 = (v_d1 + (0.6 * v_q1));
			v_d2 = m_a2.read<gen::Interp::Linear>((7.7 * v_ms));
			v_q2 = (v_q1 - (0.6 * v_d2));
			m_a2.write(v_q2);
			v_q2 = (v_d2 + (0.6 * v_q2));
			v_zz = (0.3 + (1.4 * m_sz));
			v_rt = (0.12 + ((1.6 * m_sz) * m_sz));
			v_t1 = (17.3 * v_zz);
			v_t2 = (22.9 * v_zz);
			v_t3 = (29.3 * v_zz);
			v_t4 = (34.7 * v_zz);
			m_f1 = gen::fixdenorm((m_f1 + ((m_r1.read<gen::Interp::Linear>((v_t1 * v_ms)) - m_f1) * 0.6)));
			m_f2 = gen::fixdenorm((m_f2 + ((m_r2.read<gen::Interp::Linear>((v_t2 * v_ms)) - m_f2) * 0.55)));
			m_f3 = gen::fixdenorm((m_f3 + ((m_r3.read<gen::Interp::Linear>((v_t3 * v_ms)) - m_f3) * 0.6)));
			m_f4 = gen::fixdenorm((m_f4 + ((m_r4.read<gen::Interp::Linear>((v_t4 * v_ms)) - m_f4) * 0.55)));
			v_g1 = (m_f1 * gen::pow(10.0, gen::div(((-0.003) * v_t1), v_rt)));
			v_g2 = (m_f2 * gen::pow(10.0, gen::div(((-0.003) * v_t2), v_rt)));
			v_g3 = (m_f3 * gen::pow(10.0, gen::div(((-0.003) * v_t3), v_rt)));
			v_g4 = (m_f4 * gen::pow(10.0, gen::div(((-0.003) * v_t4), v_rt)));
			v_hh = ((((v_g1 + v_g2) + v_g3) + v_g4) * 0.5);
			m_r1.write(((v_q2 + v_g1) - v_hh));
			m_r2.write(((v_q2 + v_g2) - v_hh));
			m_r3.write(((v_q2 + v_g3) - v_hh));
			m_r4.write(((v_q2 + v_g4) - v_hh));
			v_wl = ((((m_f1 + m_f3) * 0.6) * m_gn) * m_sm);
			v_wr = ((((m_f2 + m_f4) * 0.6) * m_gn) * m_sm);
		}
		v_mi = ((v_wl + v_wr) * 0.5);
		v_sd = (((v_wl - v_wr) * 0.5) * m_sw);
		v_l = (((v_in1 + v_mi) + v_sd) * m_og);
		v_r = (((v_in2 + v_mi) - v_sd) * m_og);
		v_al = gen::abs(v_l);
		v_ar = gen::abs(v_r);
		if (v_al > 0.7) {
			v_l = (gen::sign(v_l) * (0.7 + (0.3 * gen::tanh(((v_al - 0.7) / 0.3)))));
		}
		if (v_ar > 0.7) {
			v_r = (gen::sign(v_r) * (0.7 + (0.3 * gen::tanh(((v_ar - 0.7) / 0.3)))));
		}
		v_out1 = v_l;
		v_out2 = v_r;
		out[0] = v_out1; out[1] = v_out2;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_rom = 0.3;
	double m_siz = 0.4;
	double m_rgt = 180.0;
	double m_wid = 0.1;
	double m_olv = 0.0;
	double m_hl = 0.0;
	double m_f1 = 0.0;
	double m_f2 = 0.0;
	double m_f3 = 0.0;
	double m_f4 = 0.0;
	double m_ef = 0.0;
	double m_es = 0.0;
	double m_hd = 0.0;
	double m_gn = 0.0;
	double m_sm = 0.3;
	double m_sz = 0.4;
	double m_sw = 0.1;
	double m_og = 1.0;
	double m_qt = 0.0;
	gen::Delay<4000> m_a1;
	gen::Delay<4000> m_a2;
	gen::Delay<12000> m_r1;
	gen::Delay<12000> m_r2;
	gen::Delay<12000> m_r3;
	gen::Delay<12000> m_r4;
};
