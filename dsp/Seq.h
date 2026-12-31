// Generato da tools/genexpr2cpp.js a partire da sequencer.genexpr: non modificare a mano.
#pragma once
#include "genrt.h"

class Seq
{
public:
	enum Param { p_bt, p_play, p_bar, p_spb, p_len, p_mset, p_run, p_bars, p_ping, p_mmd, p_mut, p_mev, p_slk, p_seed, p_bra, p_brb, p_bac, p_ga, p_gb, p_gc, p_gd, p_lon, p_ls, p_ll, numParams };
	static constexpr int numIns = 1, numOuts = 10;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_bt: m_bt = gen::clamp(v, -1e30, 1e30); break;
			case p_play: m_play = gen::clamp(v, -1e30, 1e30); break;
			case p_bar: m_bar = gen::clamp(v, -1e30, 1e30); break;
			case p_spb: m_spb = gen::clamp(v, -1e30, 1e30); break;
			case p_len: m_len = gen::clamp(v, -1e30, 1e30); break;
			case p_mset: m_mset = gen::clamp(v, -1e30, 1e30); break;
			case p_run: m_run = gen::clamp(v, -1e30, 1e30); break;
			case p_bars: m_bars = gen::clamp(v, -1e30, 1e30); break;
			case p_ping: m_ping = gen::clamp(v, -1e30, 1e30); break;
			case p_mmd: m_mmd = gen::clamp(v, -1e30, 1e30); break;
			case p_mut: m_mut = gen::clamp(v, -1e30, 1e30); break;
			case p_mev: m_mev = gen::clamp(v, -1e30, 1e30); break;
			case p_slk: m_slk = gen::clamp(v, -1e30, 1e30); break;
			case p_seed: m_seed = gen::clamp(v, -1e30, 1e30); break;
			case p_bra: m_bra = gen::clamp(v, -1e30, 1e30); break;
			case p_brb: m_brb = gen::clamp(v, -1e30, 1e30); break;
			case p_bac: m_bac = gen::clamp(v, -1e30, 1e30); break;
			case p_ga: m_ga = gen::clamp(v, -1e30, 1e30); break;
			case p_gb: m_gb = gen::clamp(v, -1e30, 1e30); break;
			case p_gc: m_gc = gen::clamp(v, -1e30, 1e30); break;
			case p_gd: m_gd = gen::clamp(v, -1e30, 1e30); break;
			case p_lon: m_lon = gen::clamp(v, -1e30, 1e30); break;
			case p_ls: m_ls = gen::clamp(v, -1e30, 1e30); break;
			case p_ll: m_ll = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	void bind_dat(const gen::Buffer& b) noexcept { m_dat = b; }
	void bind_par(const gen::Buffer& b) noexcept { m_par = b; }
	void bind_st(const gen::Buffer& b) noexcept { m_st = b; }
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_ct = 0.0;
		m_phz = 0.0;
		m_bps = 2.0;
		m_mp = 0.0;
		m_msz = 0.0;
		m_mu = 0.0;
		m_mcy = (-1.0);
		m_dir = 1.0;
		m_rnz = 0.0;
		m_age = 0.0;
		m_boot = 0.0;
		m_lastp.clear();
		m_rleft.clear();
		m_rnext.clear();
		m_rdiv.clear();
		m_rvel.clear();
		m_bon.clear();
		m_bti.clear();
		m_bnx.clear();
		m_hc.clear();
		m_lte.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0];
		double v_out1 = 0.0, v_out2 = 0.0, v_out3 = 0.0, v_out4 = 0.0, v_out5 = 0.0, v_out6 = 0.0, v_out7 = 0.0, v_out8 = 0.0, v_out9 = 0.0, v_out10 = 0.0;
		double v_ph = 0.0, v_dph = 0.0, v_beats = 0.0, v_p = 0.0, v_L = 0.0, v_gcy = 0.0, v_going = 0.0, v_t = 0.0, v_mute = 0.0, v_held = 0.0;
		double v_tr = 0.0, v_wason = 0.0, v_bb = 0.0, v_nx = 0.0, v_j = 0.0, v_ac = 0.0, v_pl = 0.0, v_dp = 0.0, v_first = 0.0, v_lb = 0.0;
		double v_le = 0.0, v_back = 0.0, v_rq = 0.0, v_rl = 0.0, v_rn = 0.0, v_rd = 0.0, v_c = 0.0, v_kt = 0.0, v_k = 0.0, v_cyc = 0.0;
		double v_i = 0.0, v_o = 0.0, v_te = 0.0, v_late = 0.0, v_was = 0.0, v_ba = 0.0, v_bb2 = 0.0, v_oa = 0.0, v_ob = 0.0, v_w = 0.0;
		double v_on = 0.0, v_va = 0.0, v_vb = 0.0, v_vel = 0.0, v_prb = 0.0, v_rat = 0.0, v_ep = 0.0, v_hm = 0.0, v_hk = 0.0, v_bend = 0.0;
		double v_gs = 0.0, v_gp = 0.0, v_n = 0.0, v_lk = 0.0, v_am = 0.0, v_nh = 0.0;
		v_ph = v_in1;
		v_dph = (v_ph - m_phz);
		m_phz = v_ph;
		if ((v_dph > 0.0) && (v_dph < 0.01)) {
			m_bps = (v_dph * sr);
		}
		if (v_dph < (-0.5)) {
			v_dph = (v_dph + 1.0);
		}
		v_beats = (gen::floor(((m_bt - v_ph) + 0.5)) + v_ph);
		if (((m_lon > 0.5) && (v_beats >= ((m_ls + m_ll) - 0.0000001))) && (m_bt < (m_ls + m_ll))) {
			v_beats = (v_beats - m_ll);
		}
		v_p = (v_beats * m_spb);
		v_L = gen::clamp(gen::floor(m_len), 1.0, 64.0);
		if (m_mset != m_msz) {
			m_mp = (m_mset - (2.0 * gen::floor((m_mset * 0.5))));
			m_msz = m_mset;
		}
		if (m_run != m_rnz) {
			m_dir = 1.0;
			m_rnz = m_run;
		}
		if (((m_play > 0.5) && (v_dph > 0.0)) && (v_dph < 0.01)) {
			m_mp = (m_mp + gen::div(((m_run * m_dir) * v_dph), gen::max(0.25, (m_bars * m_bar))));
			if ((m_mp > 1.0) || (m_mp < 0.0)) {
				m_mp = gen::clamp(m_mp, 0.0, 1.0);
				if (m_ping > 0.5) {
					m_dir = (-m_dir);
				}
			}
		}
		v_gcy = gen::floor(gen::div(v_p, v_L));
		if (((m_mmd < 0.5) || (v_gcy != m_mcy)) || (m_play < 0.5)) {
			m_mu = m_mp;
		}
		m_mcy = v_gcy;
		m_boot = gen::min(9.0, (m_boot + 1.0));
		v_going = (((m_play > 0.5) && (m_boot > 8.5)) ? 1.0 : 0.0);
		m_age = (m_age + 1.0);
		if (v_going < 0.5) {
			m_age = 0.0;
		}
		v_t = m_ct;
		m_ct = (m_ct + 1.0);
		if (m_ct > 7.0) {
			m_ct = 0.0;
		}
		v_mute = m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0);
		v_held = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((8.0 + v_t), 0.0);
		v_tr = 0.0;
		v_wason = m_bon.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0);
		if (v_held > 0.5) {
			v_bb = m_bti.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0);
			v_nx = m_bnx.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0);
			if (v_wason < 0.5) {
				v_bb = 0.0;
				v_nx = 0.0;
				m_bon.poke(1.0, v_t, 0.0);
				m_rleft.poke(0.0, v_t, 0.0);
				for (v_j = 0.0; (v_j < 6.0); v_j = (v_j + 1.0)) {
					m_st.poke(0.0, ((16.0 + (v_t * 8.0)) + v_j), 0.0);
				}
			}
			if (v_bb >= v_nx) {
				v_ac = 0.0;
				if (m_bac > 0.0) {
					v_ac = gen::min(1.0, gen::div(v_bb, m_bac));
				}
				v_tr = (0.65 + (0.3 * v_ac));
				v_nx = (v_nx + gen::max(0.01, (m_bra * gen::pow(gen::max(0.01, gen::div(m_brb, gen::max(0.001, m_bra))), v_ac))));
				m_bnx.poke(v_nx, v_t, 0.0);
			}
			m_bti.poke((v_bb + gen::div((8.0 * m_bps), sr)), v_t, 0.0);
		} else if (v_wason > 0.5) {
			m_bon.poke(0.0, v_t, 0.0);
		}
		if (v_going < 0.5) {
			m_lastp.poke((-1000000000.0), v_t, 0.0);
			m_rleft.poke(0.0, v_t, 0.0);
			m_lte.poke((-1000000000.0), v_t, 0.0);
		} else {
			v_pl = m_lastp.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0);
			v_dp = (v_p - v_pl);
			v_first = 0.0;
			v_lb = (m_ls * m_spb);
			v_le = ((m_ls + m_ll) * m_spb);
			if (v_pl < (-100000000.0)) {
				v_pl = (v_p - ((0.03 * m_spb) * m_bps));
				v_first = 1.0;
			} else if ((v_dp < 0.0) || (v_dp > 0.5)) {
				v_back = 0.003;
				if (m_age < (0.1 * sr)) {
					v_back = 0.03;
				}
				v_pl = (v_p - ((v_back * m_spb) * m_bps));
				if (((m_lon > 0.5) && (v_dp < 0.0)) && (gen::abs(((v_dp + v_le) - v_lb)) < 0.1)) {
					v_pl = gen::max(v_pl, (v_lb - 0.000001));
					v_rq = m_rnext.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0);
					m_rnext.poke(((v_rq - v_le) + v_lb), v_t, 0.0);
				} else {
					m_rleft.poke(0.0, v_t, 0.0);
				}
			}
			m_lastp.poke(v_p, v_t, 0.0);
			v_rl = m_rleft.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0);
			if ((v_rl > 0.5) && (v_held < 0.5)) {
				v_rn = m_rnext.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0);
				if (v_p >= v_rn) {
					v_tr = m_rvel.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0);
					v_rd = m_rdiv.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0);
					m_rvel.poke((v_tr * 0.88), v_t, 0.0);
					m_rleft.poke((v_rl - 1.0), v_t, 0.0);
					m_rnext.poke((v_rn + v_rd), v_t, 0.0);
				}
			}
			for (v_c = 0.0; (v_c < 2.0); v_c = (v_c + 1.0)) {
				v_kt = (gen::floor(v_p) + v_c);
				v_k = v_kt;
				if ((((v_c > 0.5) && (m_lon > 0.5)) && (v_p < v_le)) && (gen::abs((v_kt - v_le)) < 0.001)) {
					v_k = gen::floor((v_lb + 0.5));
				}
				v_cyc = gen::floor(gen::div(v_k, v_L));
				v_i = (v_k - (v_L * v_cyc));
				v_o = 0.0;
				if (m_slk > 0.0) {
					v_o = ((((f_hsh((v_t + 1.0), v_i, (3.0 + (16.0 * v_cyc)), m_seed) * 2.0) - 1.0) * 0.45) * m_slk);
				}
				v_te = (v_kt + v_o);
				v_late = (((v_first * ((v_c < 0.5) ? 1.0 : 0.0)) * ((v_o < 0.0) ? 1.0 : 0.0)) * (((v_p - v_kt) < gen::clamp(((0.06 * m_spb) * m_bps), 0.25, 0.5)) ? 1.0 : 0.0));
				v_was = m_lte.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0);
				if ((((((v_te > v_pl) || (v_late > 0.5)) && (v_te <= v_p)) && (v_mute < 0.5)) && (v_held < 0.5)) && ((m_age > (0.1 * sr)) || (gen::abs((v_te - v_was)) > 0.001))) {
					m_lte.poke(v_te, v_t, 0.0);
					v_ba = (((v_t * 64.0) + v_i) * 16.0);
					v_bb2 = (v_ba + 8192.0);
					v_oa = ((m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(v_ba, 0.0) > 0.5) ? 1.0 : 0.0);
					v_ob = ((m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(v_bb2, 0.0) > 0.5) ? 1.0 : 0.0);
					v_w = ((m_mu > (0.001 + (0.998 * f_hsh((v_t + 1.0), v_i, 1.0, m_seed)))) ? 1.0 : 0.0);
					v_on = ((v_oa * (1.0 - v_w)) + (v_ob * v_w));
					if ((v_oa * v_ob) > 0.5) {
						v_w = m_mu;
					}
					v_va = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_ba + 1.0), 0.0);
					v_vb = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_bb2 + 1.0), 0.0);
					v_vel = (v_va + ((v_vb - v_va) * v_w));
					v_va = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_ba + 2.0), 0.0);
					v_vb = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_bb2 + 2.0), 0.0);
					v_prb = (v_va + ((v_vb - v_va) * v_w));
					v_va = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_ba + 3.0), 0.0);
					v_vb = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_bb2 + 3.0), 0.0);
					v_rat = gen::floor(((v_va + ((v_vb - v_va) * v_w)) + 0.5));
					v_ep = 0.0;
					if (m_mev > 0.5) {
						v_ep = gen::floor((gen::div(v_cyc, m_mev) + f_hsh((v_t + 1.0), v_i, 2.0, m_seed)));
					}
					v_hm = f_hsh((v_t + 1.0), v_i, (4.0 + (16.0 * v_ep)), m_seed);
					v_hk = f_hsh((v_t + 1.0), v_i, (5.0 + (16.0 * v_ep)), m_seed);
					v_bend = 0.0;
					if (v_on > 0.5) {
						if (v_hm < (m_mut * 0.6)) {
							if (v_hk < 0.3) {
								v_on = 0.0;
							} else if (v_hk < 0.5) {
								v_rat = (2.0 + gen::floor(((v_hk - 0.3) * 14.99)));
							} else {
								v_bend = 1.0;
							}
						}
					} else if (v_hm < (m_mut * 0.12)) {
						v_on = 1.0;
						v_vel = (0.35 + (0.35 * v_hk));
						v_prb = 1.0;
						v_rat = 1.0;
						v_bend = 1.0;
						v_w = 0.0;
					}
					if (m_ga > 0.5) {
						v_gs = (((m_ga + m_gb) + m_gc) + m_gd);
						v_gp = (v_kt - (v_gs * gen::floor(gen::div(v_kt, v_gs))));
						v_ac = 0.55;
						if (v_gp < 0.5) {
							v_ac = 1.25;
						} else if ((m_gb > 0.5) && (v_gp == m_ga)) {
							v_ac = 1.05;
						} else if ((m_gc > 0.5) && (v_gp == (m_ga + m_gb))) {
							v_ac = 1.05;
						} else if ((m_gd > 0.5) && (v_gp == ((m_ga + m_gb) + m_gc))) {
							v_ac = 1.05;
						}
						v_vel = (v_vel * v_ac);
					}
					if ((v_on > 0.5) && (v_prb < 0.995)) {
						if (f_hsh((v_t + 1.0), v_i, (6.0 + (16.0 * v_cyc)), m_seed) >= v_prb) {
							v_on = 0.0;
						}
					}
					if (v_on > 0.5) {
						v_tr = gen::clamp(v_vel, 0.001, 1.0);
						v_n = gen::clamp(v_rat, 1.0, 8.0);
						m_rleft.poke((v_n - 1.0), v_t, 0.0);
						m_rdiv.poke(gen::div(1.0, v_n), v_t, 0.0);
						m_rnext.poke((v_te + gen::div(1.0, v_n)), v_t, 0.0);
						m_rvel.poke((v_tr * 0.88), v_t, 0.0);
						for (v_j = 0.0; (v_j < 6.0); v_j = (v_j + 1.0)) {
							v_va = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(((v_ba + 4.0) + v_j), 0.0);
							v_vb = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(((v_bb2 + 4.0) + v_j), 0.0);
							v_lk = (v_va + ((v_vb - v_va) * v_w));
							if (v_bend > 0.5) {
								v_am = (0.25 + (0.35 * m_mut));
								if (v_j < 0.5) {
									v_am = (3.0 + (9.0 * m_mut));
								}
								v_lk = (v_lk + (((f_hsh((v_t + 1.0), v_i, ((7.0 + v_j) + (16.0 * v_ep)), m_seed) * 2.0) - 1.0) * v_am));
							}
							m_st.poke(v_lk, ((16.0 + (v_t * 8.0)) + v_j), 0.0);
						}
					}
				}
			}
		}
		if (v_tr > 0.0) {
			v_nh = (m_hc.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0) + 1.0);
			m_hc.poke(v_nh, v_t, 0.0);
			m_st.poke(v_nh, (8.0 + v_t), 0.0);
		}
		if (v_t < 0.5) {
			m_st.poke((gen::floor(v_p) - (v_L * v_gcy)), 0.0, 0.0);
			m_st.poke(v_gcy, 1.0, 0.0);
			m_st.poke(m_mp, 2.0, 0.0);
			m_st.poke(m_play, 3.0, 0.0);
			m_st.poke(m_bps, 4.0, 0.0);
			m_st.poke((m_run * m_dir), 5.0, 0.0);
			m_st.poke(m_mu, 6.0, 0.0);
		}
		v_out1 = (((v_t == 0.0) ? 1.0 : 0.0) * v_tr);
		v_out2 = (((v_t == 1.0) ? 1.0 : 0.0) * v_tr);
		v_out3 = (((v_t == 2.0) ? 1.0 : 0.0) * v_tr);
		v_out4 = (((v_t == 3.0) ? 1.0 : 0.0) * v_tr);
		v_out5 = (((v_t == 4.0) ? 1.0 : 0.0) * v_tr);
		v_out6 = (((v_t == 5.0) ? 1.0 : 0.0) * v_tr);
		v_out7 = (((v_t == 6.0) ? 1.0 : 0.0) * v_tr);
		v_out8 = (((v_t == 7.0) ? 1.0 : 0.0) * v_tr);
		v_out9 = v_beats;
		v_out10 = m_bps;
		out[0] = v_out1; out[1] = v_out2; out[2] = v_out3; out[3] = v_out4; out[4] = v_out5; out[5] = v_out6; out[6] = v_out7; out[7] = v_out8; out[8] = v_out9; out[9] = v_out10;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double f_hsh(double v_a, double v_b, double v_c, double v_d) noexcept
	{
		double v_x = 0.0;
		v_x = (gen::sin(((((v_a * 12.9898) + (v_b * 78.233)) + (v_c * 37.719)) + (v_d * 4.581))) * 43758.5453);
		return (v_x - gen::floor(v_x));
	}
	double sr = 48000.0;
	gen::Noise rng;
	double m_bt = 0.0;
	double m_play = 0.0;
	double m_bar = 4.0;
	double m_spb = 4.0;
	double m_len = 48.0;
	double m_mset = 0.0;
	double m_run = 0.0;
	double m_bars = 16.0;
	double m_ping = 0.0;
	double m_mmd = 0.0;
	double m_mut = 0.0;
	double m_mev = 8.0;
	double m_slk = 0.0;
	double m_seed = 1.0;
	double m_bra = 0.25;
	double m_brb = 0.0625;
	double m_bac = 2.0;
	double m_ga = 0.0;
	double m_gb = 0.0;
	double m_gc = 0.0;
	double m_gd = 0.0;
	double m_lon = 0.0;
	double m_ls = 0.0;
	double m_ll = 4.0;
	double m_ct = 0.0;
	double m_phz = 0.0;
	double m_bps = 2.0;
	double m_mp = 0.0;
	double m_msz = 0.0;
	double m_mu = 0.0;
	double m_mcy = (-1.0);
	double m_dir = 1.0;
	double m_rnz = 0.0;
	double m_age = 0.0;
	double m_boot = 0.0;
	gen::Data<8, 1> m_lastp;
	gen::Data<8, 1> m_rleft;
	gen::Data<8, 1> m_rnext;
	gen::Data<8, 1> m_rdiv;
	gen::Data<8, 1> m_rvel;
	gen::Data<8, 1> m_bon;
	gen::Data<8, 1> m_bti;
	gen::Data<8, 1> m_bnx;
	gen::Data<8, 1> m_hc;
	gen::Data<8, 1> m_lte;
	gen::Buffer m_dat;
	gen::Buffer m_par;
	gen::Buffer m_st;
};
