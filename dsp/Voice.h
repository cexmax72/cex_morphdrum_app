// Generato da tools/genexpr2cpp.js a partire da voice.genexpr: non modificare a mano.
#pragma once
#include "genrt.h"

class Voice
{
public:
	enum Param { p_trk, p_typ, p_pit, p_swp, p_tim, p_dec, p_fm, p_rto, p_nzz, p_cut, p_gat, p_drv, p_pan, p_wid, p_lev, p_mgat, p_hit, numParams };
	static constexpr int numIns = 1, numOuts = 2;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_trk: m_trk = gen::clamp(v, -1e30, 1e30); break;
			case p_typ: m_typ = gen::clamp(v, -1e30, 1e30); break;
			case p_pit: m_pit = gen::clamp(v, -1e30, 1e30); break;
			case p_swp: m_swp = gen::clamp(v, -1e30, 1e30); break;
			case p_tim: m_tim = gen::clamp(v, -1e30, 1e30); break;
			case p_dec: m_dec = gen::clamp(v, -1e30, 1e30); break;
			case p_fm: m_fm = gen::clamp(v, -1e30, 1e30); break;
			case p_rto: m_rto = gen::clamp(v, -1e30, 1e30); break;
			case p_nzz: m_nzz = gen::clamp(v, -1e30, 1e30); break;
			case p_cut: m_cut = gen::clamp(v, -1e30, 1e30); break;
			case p_gat: m_gat = gen::clamp(v, -1e30, 1e30); break;
			case p_drv: m_drv = gen::clamp(v, -1e30, 1e30); break;
			case p_pan: m_pan = gen::clamp(v, -1e30, 1e30); break;
			case p_wid: m_wid = gen::clamp(v, -1e30, 1e30); break;
			case p_lev: m_lev = gen::clamp(v, -1e30, 1e30); break;
			case p_mgat: m_mgat = gen::clamp(v, -1e30, 1e30); break;
			case p_hit: m_hit = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	void bind_st(const gen::Buffer& b) noexcept { m_st = b; }
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_hz = 0.0;
		m_vv = 0.0;
		m_ee = 0.0;
		m_pe = 0.0;
		m_age = 1000000000.0;
		m_p1 = 0.0;
		m_p2 = 0.0;
		m_p3 = 0.0;
		m_p4 = 0.0;
		m_p5 = 0.0;
		m_pm = 0.0;
		m_fb = 0.0;
		m_shp = 0.0;
		m_shv = 0.0;
		m_kp = 0.0;
		m_kd = 0.0;
		m_kf = 0.0;
		m_kn = 0.0;
		m_kc = 0.0;
		m_kg = 0.0;
		m_rs = 0.0;
		m_xz = 0.0;
		m_a1 = 0.0;
		m_a2 = 0.0;
		m_n1 = 0.0;
		m_n2 = 0.0;
		m_cs = 12000.0;
		m_sl = 0.0;
		m_sr = 0.0;
		m_gs = 1.0;
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0];
		double v_out1 = 0.0, v_out2 = 0.0;
		double v_v = 0.0, v_lk = 0.0, v_b = 0.0, v_y0 = 0.0, v_y1 = 0.0, v_pp = 0.0, v_gg = 0.0, v_ms = 0.0, v_x = 0.0, v_note = 0.0;
		double v_f = 0.0, v_w = 0.0, v_fa = 0.0, v_ix = 0.0, v_wm = 0.0, v_md = 0.0, v_wn = 0.0, v_nm = 0.0, v_bd = 0.0, v_q = 0.0;
		double v_g = 0.0, v_h1 = 0.0, v_u3 = 0.0, v_u1 = 0.0, v_u2 = 0.0, v_up = 0.0, v_dm = 0.0, v_gm = 0.0, v_dv = 0.0, v_d = 0.0;
		double v_fc = 0.0, v_c1 = 0.0, v_c2 = 0.0, v_c3 = 0.0;
		v_v = v_in1;
		v_lk = 1.0;
		if (m_hit != m_hz) {
			if (m_hit > 0.0) {
				v_v = (m_hit - (2.0 * gen::floor((m_hit * 0.5))));
				v_lk = 0.0;
			}
			m_hz = m_hit;
		}
		if (v_v > 0.0) {
			v_b = (16.0 + (m_trk * 8.0));
			m_kp = (v_lk * m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_b, 0.0));
			m_kd = (v_lk * m_st.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 1.0), 0.0));
			m_kf = (v_lk * m_st.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 2.0), 0.0));
			m_kn = (v_lk * m_st.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 3.0), 0.0));
			m_kc = (v_lk * m_st.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 4.0), 0.0));
			m_kg = (v_lk * m_st.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 5.0), 0.0));
			m_rs = (m_rs + m_xz);
			m_vv = gen::min(1.0, v_v);
			m_ee = 1.0;
			m_pe = 1.0;
			m_age = 0.0;
			m_p1 = 0.0;
			m_p2 = 0.0;
			m_p3 = 0.0;
			m_p4 = 0.0;
			m_p5 = 0.0;
			m_pm = 0.0;
			m_fb = 0.0;
			m_gs = 1.0;
			m_cs = gen::clamp((m_cut * gen::pow(2.0, (6.0 * m_kc))), 30.0, gen::min(20000.0, (sr * 0.45)));
		}
		v_y0 = 0.0;
		v_y1 = 0.0;
		v_pp = gen::clamp((m_pan * m_wid), (-1.0), 1.0);
		v_gg = gen::dbtoa(m_lev);
		m_sl = (m_sl + (((v_gg * gen::min(1.0, (1.0 - v_pp))) - m_sl) * 0.005));
		m_sr = (m_sr + (((v_gg * gen::min(1.0, (1.0 + v_pp))) - m_sr) * 0.005));
		if ((((m_ee * m_gs) > 0.00001) || (gen::abs(m_rs) > 0.00001)) || (gen::max(gen::abs(m_a1), gen::abs(m_a2)) > 0.000001)) {
			v_ms = gen::div(1000.0, sr);
			v_x = 0.0;
			if ((m_ee * m_gs) > 0.00001) {
				v_note = ((m_pit + m_kp) + (m_swp * m_pe));
				v_f = gen::clamp((440.0 * gen::pow(2.0, ((v_note - 69.0) / 12.0))), 8.0, (sr * 0.3));
				v_w = gen::div(v_f, sr);
				v_fa = gen::clamp((m_fm + m_kf), 0.0, 1.0);
				v_ix = ((((v_fa * v_fa) * 9.0) * (0.25 + (0.75 * m_pe))) * (0.4 + (0.6 * m_ee)));
				v_wm = gen::min(0.45, (v_w * m_rto));
				v_ix = gen::min(v_ix, (gen::max(0.0, (gen::div(0.45, gen::max(0.0001, (v_w + v_wm))) - 1.0)) * 1.5));
				v_md = (v_ix * gen::sin((6.283185307179586 * m_pm)));
				m_pm = (m_pm + v_wm);
				m_pm = (m_pm - gen::floor(m_pm));
				v_wn = rng.noise();
				v_nm = gen::clamp((m_nzz + m_kn), 0.0, 1.0);
				v_bd = 0.0;
				if (m_typ < 0.5) {
					v_bd = gen::sin(((6.283185307179586 * m_p1) + v_md));
				} else if (m_typ < 1.5) {
					v_bd = ((0.65 * gen::sin(((6.283185307179586 * m_p1) + v_md))) + ((0.4 * gen::sin(((6.283185307179586 * m_p2) + v_md))) * m_ee));
					m_p2 = (m_p2 + (v_w * 1.593));
				} else if (m_typ < 2.5) {
					v_bd = ((0.85 * gen::sin(((6.283185307179586 * m_p1) + v_md))) + ((0.25 * gen::sin((6.283185307179586 * m_p2))) * m_ee));
					m_p2 = (m_p2 + (v_w * 1.504));
				} else if (m_typ < 3.5) {
					v_bd = (0.34 * gen::sin(((6.283185307179586 * m_p1) + v_md)));
					v_bd = (v_bd + ((0.28 * gen::sin(((6.283185307179586 * m_p2) + v_md))) * (((v_w * 1.483) < 0.45) ? 1.0 : 0.0)));
					v_bd = (v_bd + (((0.24 * gen::sin((6.283185307179586 * m_p3))) * m_ee) * (((v_w * 2.137) < 0.45) ? 1.0 : 0.0)));
					v_bd = (v_bd + (((0.2 * gen::sin((6.283185307179586 * m_p4))) * m_ee) * (((v_w * 2.951) < 0.45) ? 1.0 : 0.0)));
					v_bd = (v_bd + ((((0.18 * gen::sin((6.283185307179586 * m_p5))) * m_ee) * m_ee) * (((v_w * 4.176) < 0.45) ? 1.0 : 0.0)));
					m_p2 = (m_p2 + (v_w * 1.483));
					m_p3 = (m_p3 + (v_w * 2.137));
					m_p4 = (m_p4 + (v_w * 2.951));
					m_p5 = (m_p5 + (v_w * 4.176));
				} else if (m_typ < 4.5) {
					m_shp = (m_shp + gen::min(1.0, ((v_w * 6.0) * m_rto)));
					if (m_shp >= 1.0) {
						m_shp = (m_shp - 1.0);
						m_shv = v_wn;
					}
					v_q = (v_wn + ((m_shv - v_wn) * v_fa));
					v_g = gen::tan((3.141592653589793 * gen::min(0.45, v_w)));
					v_h1 = gen::div(1.0, (1.0 + (v_g * (v_g + 0.35))));
					v_u3 = (v_q - m_n2);
					v_u1 = ((v_h1 * m_n1) + ((v_g * v_h1) * v_u3));
					v_u2 = ((m_n2 + ((v_g * v_h1) * m_n1)) + (((v_g * v_g) * v_h1) * v_u3));
					m_n1 = gen::fixdenorm(((2.0 * v_u1) - m_n1));
					m_n2 = gen::fixdenorm(((2.0 * v_u2) - m_n2));
					v_bd = gen::clamp((v_u1 * 1.1), (-1.5), 1.5);
				} else if (m_typ < 5.5) {
					v_bd = gen::tanh((4.0 * gen::sin(((6.283185307179586 * m_p1) + v_md))));
				} else if (m_typ < 6.5) {
					v_bd = gen::sin((((6.283185307179586 * m_p1) + v_md) + (0.9 * m_fb)));
					m_fb = (0.5 * (m_fb + v_bd));
				} else {
					v_bd = ((0.6 * gen::sin((((6.283185307179586 * m_p1) + v_md) + (0.7 * m_fb)))) + (0.45 * gen::sin((6.283185307179586 * m_p2))));
					m_fb = (0.5 * (m_fb + v_bd));
					m_p2 = (m_p2 + (v_w * 0.5));
				}
				m_p1 = (m_p1 + v_w);
				m_p1 = (m_p1 - gen::floor(m_p1));
				v_x = ((v_bd * (1.0 - (0.8 * v_nm))) + ((v_wn * v_nm) * 0.6));
				v_up = gen::min(1.0, ((m_age * v_ms) / 0.3));
				v_x = (((v_x * m_ee) * v_up) * m_vv);
				v_dm = gen::clamp((m_dec * gen::pow(16.0, m_kd)), 2.0, 20000.0);
				m_ee = (m_ee * gen::exp(gen::div(((-6.9078) * v_ms), v_dm)));
				m_pe = (m_pe * gen::exp(gen::div(((-3.0) * v_ms), gen::max(0.5, m_tim))));
				m_age = (m_age + 1.0);
				v_gm = gen::clamp(((m_gat * gen::pow(16.0, m_kg)) * gen::pow(32.0, (gen::clamp(m_mgat, 0.0, 1.0) - 1.0))), 3.0, 100000.0);
				if ((((m_gat < 1999.0) || (m_kg < (-0.001))) || (m_mgat < 0.999)) && ((m_age * v_ms) > v_gm)) {
					m_gs = gen::max(0.0, (m_gs - (v_ms / 2.0)));
				}
				v_x = (v_x * m_gs);
			} else {
				m_ee = 0.0;
			}
			v_dv = gen::clamp(m_drv, 0.0, 1.0);
			v_d = (1.0 + ((v_dv * v_dv) * 24.0));
			v_x = (v_x + ((gen::div(gen::tanh((v_x * v_d)), gen::tanh(v_d)) - v_x) * gen::min(1.0, (v_dv * 5.0))));
			m_rs = gen::fixdenorm((m_rs * gen::exp(((-v_ms) / 0.4))));
			m_xz = (v_x + m_rs);
			v_fc = gen::clamp((m_cut * gen::pow(2.0, (6.0 * m_kc))), 30.0, gen::min(20000.0, (sr * 0.45)));
			m_cs = (m_cs + ((v_fc - m_cs) * 0.01));
			v_g = gen::tan(gen::div((3.141592653589793 * m_cs), sr));
			v_c1 = gen::div(1.0, (1.0 + (v_g * (v_g + 1.2))));
			v_c2 = (v_g * v_c1);
			v_c3 = (v_g * v_c2);
			v_u3 = (m_xz - m_a2);
			v_u1 = ((v_c1 * m_a1) + (v_c2 * v_u3));
			v_u2 = ((m_a2 + (v_c2 * m_a1)) + (v_c3 * v_u3));
			m_a1 = gen::fixdenorm(((2.0 * v_u1) - m_a1));
			m_a2 = gen::fixdenorm(((2.0 * v_u2) - m_a2));
			v_y0 = (v_u2 * m_sl);
			v_y1 = (v_u2 * m_sr);
		} else {
			m_ee = 0.0;
			m_rs = 0.0;
			m_xz = 0.0;
			m_a1 = 0.0;
			m_a2 = 0.0;
			m_n1 = 0.0;
			m_n2 = 0.0;
		}
		v_out1 = v_y0;
		v_out2 = v_y1;
		out[0] = v_out1; out[1] = v_out2;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_trk = 0.0;
	double m_typ = 0.0;
	double m_pit = 36.0;
	double m_swp = 24.0;
	double m_tim = 35.0;
	double m_dec = 200.0;
	double m_fm = 0.0;
	double m_rto = 1.41;
	double m_nzz = 0.0;
	double m_cut = 12000.0;
	double m_gat = 2000.0;
	double m_drv = 0.0;
	double m_pan = 0.0;
	double m_wid = 1.0;
	double m_lev = 0.0;
	double m_mgat = 1.0;
	double m_hit = 0.0;
	double m_hz = 0.0;
	double m_vv = 0.0;
	double m_ee = 0.0;
	double m_pe = 0.0;
	double m_age = 1000000000.0;
	double m_p1 = 0.0;
	double m_p2 = 0.0;
	double m_p3 = 0.0;
	double m_p4 = 0.0;
	double m_p5 = 0.0;
	double m_pm = 0.0;
	double m_fb = 0.0;
	double m_shp = 0.0;
	double m_shv = 0.0;
	double m_kp = 0.0;
	double m_kd = 0.0;
	double m_kf = 0.0;
	double m_kn = 0.0;
	double m_kc = 0.0;
	double m_kg = 0.0;
	double m_rs = 0.0;
	double m_xz = 0.0;
	double m_a1 = 0.0;
	double m_a2 = 0.0;
	double m_n1 = 0.0;
	double m_n2 = 0.0;
	double m_cs = 12000.0;
	double m_sl = 0.0;
	double m_sr = 0.0;
	double m_gs = 1.0;
	gen::Buffer m_st;
};
