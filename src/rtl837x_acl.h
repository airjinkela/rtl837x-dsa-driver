/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Copyright (C) 2025 StarField Xu <air_jinkela@163.com>
 */

#ifndef _RTL837X_ACL_H
#define _RTL837X_ACL_H

#include "rtl837x.h"

#define RTL837X_ACL_RULE_COUNT			96
#define RTL837X_ACL_TEMPLATE_COUNT		5
#define RTL837X_ACL_TEMPLATE_FIELD_COUNT	8
#define RTL837X_ACL_FIELD_SEL_COUNT		16
#define RTL837X_ACL_RANGE_COUNT			16
/* Width of the hardware port mask fields, ports 0-9. */
#define RTL837X_ACL_PORT_COUNT			10
#define RTL837X_ACL_PORT_MASK_MAX		0x3ff
#define RTL837X_ACL_GPIO_PIN_COUNT		4

/*
 * ACL rule field types. Each of the eight fields of an ACL rule is decoded
 * according to the selected template; these values describe what a field
 * matches.
 */
enum rtl837x_acl_field_type {
	RTL837X_ACL_DMAC0 = 0x00,
	RTL837X_ACL_DMAC1,
	RTL837X_ACL_DMAC2,
	RTL837X_ACL_SMAC0,
	RTL837X_ACL_SMAC1,
	RTL837X_ACL_SMAC2,
	RTL837X_ACL_ETHERTYPE,
	RTL837X_ACL_STAG,
	RTL837X_ACL_CTAG,

	RTL837X_ACL_IP4SIP0 = 0x10,
	RTL837X_ACL_IP4SIP1,
	RTL837X_ACL_IP4DIP0,
	RTL837X_ACL_IP4DIP1,

	RTL837X_ACL_VIDRANGE = 0x30,
	RTL837X_ACL_IPRANGE,
	RTL837X_ACL_PORTRANGE,
	RTL837X_ACL_FIELD_VALID,
	RTL837X_ACL_IPTOSPROTO,
	RTL837X_ACL_L4SPORT,
	RTL837X_ACL_L4DPORT,

	RTL837X_ACL_FIELD_SELECT00 = 0x40,
	RTL837X_ACL_FIELD_SELECT01,
	RTL837X_ACL_FIELD_SELECT02,
	RTL837X_ACL_FIELD_SELECT03,
	RTL837X_ACL_FIELD_SELECT04,
	RTL837X_ACL_FIELD_SELECT05,
	RTL837X_ACL_FIELD_SELECT06,
	RTL837X_ACL_FIELD_SELECT07,
	RTL837X_ACL_FIELD_SELECT08,
	RTL837X_ACL_FIELD_SELECT09,
	RTL837X_ACL_FIELD_SELECT10,
	RTL837X_ACL_FIELD_SELECT11,
	RTL837X_ACL_FIELD_SELECT12,
	RTL837X_ACL_FIELD_SELECT13,
	RTL837X_ACL_FIELD_SELECT14,
	RTL837X_ACL_FIELD_SELECT15,
};

/* Where a user-defined 16-bit field selector starts reading the packet. */
enum rtl837x_acl_field_sel_format {
	RTL837X_ACL_FIELD_SEL_DEFAULT = 0,
	RTL837X_ACL_FIELD_SEL_RAW,
	RTL837X_ACL_FIELD_SEL_LLC,
	RTL837X_ACL_FIELD_SEL_IPV4,
	RTL837X_ACL_FIELD_SEL_ARP,
	RTL837X_ACL_FIELD_SEL_IPV6,
	RTL837X_ACL_FIELD_SEL_IP_PAYLOAD,
	RTL837X_ACL_FIELD_SEL_L4_PAYLOAD,
};

enum rtl837x_acl_vid_range_type {
	RTL837X_ACL_VID_RANGE_UNUSED = 0,
	RTL837X_ACL_VID_RANGE_CVID,
	RTL837X_ACL_VID_RANGE_SVID,
};

enum rtl837x_acl_ip_range_type {
	RTL837X_ACL_IP_RANGE_UNUSED = 0,
	RTL837X_ACL_IP_RANGE_IPV4_SIP,
	RTL837X_ACL_IP_RANGE_IPV4_DIP,
	RTL837X_ACL_IP_RANGE_IPV6_SIP_PREFIX,
	RTL837X_ACL_IP_RANGE_IPV6_DIP_PREFIX,
};

enum rtl837x_acl_port_range_type {
	RTL837X_ACL_PORT_RANGE_UNUSED = 0,
	RTL837X_ACL_PORT_RANGE_SOURCE,
	RTL837X_ACL_PORT_RANGE_DESTINATION,
	RTL837X_ACL_PORT_RANGE_END,
};

/*
 * Tag existence flags stored in the rule data tag_pppoe field. Bit 0: C-tag,
 * bit 1: S-tag, bit 2: PPPoE session frame.
 */
enum rtl837x_acl_tag_flag {
	RTL837X_ACL_TAG_CTAG = BIT(0),
	RTL837X_ACL_TAG_STAG = BIT(1),
	RTL837X_ACL_TAG_PPPOE = BIT(2),
	RTL837X_ACL_TAG_FLAG_MASK = GENMASK(2, 0),
};

/*
 * Tag care masks stored in the rule care tag_pppoe field. The bit positions
 * match &enum rtl837x_acl_tag_flag; a set bit requires the corresponding tag
 * flag to match the data value.
 */
enum rtl837x_acl_tag_mask {
	RTL837X_ACL_TAG_MASK_NONE = 0,
	RTL837X_ACL_TAG_MASK_CTAG = BIT(0),
	RTL837X_ACL_TAG_MASK_STAG = BIT(1),
	RTL837X_ACL_TAG_MASK_PPPOE = BIT(2),
	RTL837X_ACL_TAG_MASK_ALL = GENMASK(2, 0),
};

/* Layer 3 frame format stored in the rule data l3_fmt field. */
enum rtl837x_acl_l3_fmt {
	RTL837X_ACL_L3_FMT_OTHER = 0,
	RTL837X_ACL_L3_FMT_ARP,
	RTL837X_ACL_L3_FMT_IPV4,
	RTL837X_ACL_L3_FMT_IPV6,
	RTL837X_ACL_L3_FMT_MASK = GENMASK(1, 0),
};

/* Layer 4 frame format stored in the rule data l4_fmt field. */
enum rtl837x_acl_l4_fmt {
	RTL837X_ACL_L4_FMT_OTHER = 0,
	RTL837X_ACL_L4_FMT_ICMP,
	RTL837X_ACL_L4_FMT_IGMP,
	RTL837X_ACL_L4_FMT_TCP,
	RTL837X_ACL_L4_FMT_UDP,
	RTL837X_ACL_L4_FMT_RSVD1,
	RTL837X_ACL_L4_FMT_RSVD2,
	RTL837X_ACL_L4_FMT_NONE,
	RTL837X_ACL_L4_FMT_MASK = GENMASK(2, 0),
};

/* Action enable bits stored in the per-rule ACL_ACT_CTRL register. */
enum rtl837x_acl_act_enable {
	RTL837X_ACL_ACT_EN_CVLAN = BIT(0),
	RTL837X_ACL_ACT_EN_SVLAN = BIT(1),
	RTL837X_ACL_ACT_EN_PRI = BIT(2),
	RTL837X_ACL_ACT_EN_RMK = BIT(3),
	RTL837X_ACL_ACT_EN_POLICING_LOG = BIT(4),
	RTL837X_ACL_ACT_EN_FWD = BIT(5),
	RTL837X_ACL_ACT_EN_INT_GPIO = BIT(6),
	RTL837X_ACL_ACT_EN_BYPASS = BIT(7),
	RTL837X_ACL_ACT_EN_ALL = GENMASK(7, 0),
};

/**
 * enum rtl837x_acl_fwd_action - forwarding action type
 * @RTL837X_ACL_FWD_ACTION_COPY: forward normally and add the ports in
 *	fwd_port_mask as extra destination ports
 * @RTL837X_ACL_FWD_ACTION_REDIRECT: send the frame only to the ports in
 *	fwd_port_mask; an empty mask drops the frame
 * @RTL837X_ACL_FWD_ACTION_MIRROR: forward normally and mirror a copy to the ports
 *	in fwd_port_mask
 * @RTL837X_ACL_FWD_ACTION_TRAP_INT_CPU: trap the frame to the internal CPU
 * @RTL837X_ACL_FWD_ACTION_TRAP_EXT_CPU: trap the frame to the external CPU
 * @RTL837X_ACL_FWD_ACTION_TRAP_INT_EXT_CPU: trap the frame to both the
 *	internal and external CPU
 */
enum rtl837x_acl_fwd_action {
	RTL837X_ACL_FWD_ACTION_COPY = 0,
	RTL837X_ACL_FWD_ACTION_REDIRECT,
	RTL837X_ACL_FWD_ACTION_MIRROR,
	RTL837X_ACL_FWD_ACTION_TRAP_INT_CPU,
	RTL837X_ACL_FWD_ACTION_TRAP_EXT_CPU,
	RTL837X_ACL_FWD_ACTION_TRAP_INT_EXT_CPU,
};

/**
 * enum rtl837x_acl_cvlan_action - C-VLAN (customer VLAN) action type
 * @RTL837X_ACL_CVLAN_ACTION_INGRESS: assign cvid to the C-VLAN of an
 *	untagged or classified ingress frame
 * @RTL837X_ACL_CVLAN_ACTION_EGRESS: use cvid as the C-VLAN VID on egress
 * @RTL837X_ACL_CVLAN_ACTION_SVID: copy the S-VLAN VID into the C-VLAN VID
 * @RTL837X_ACL_CVLAN_ACTION_POLICING_1: use cvid as the meter index for the
 *	second policer
 */
enum rtl837x_acl_cvlan_action {
	RTL837X_ACL_CVLAN_ACTION_INGRESS = 0,
	RTL837X_ACL_CVLAN_ACTION_EGRESS,
	RTL837X_ACL_CVLAN_ACTION_SVID,
	RTL837X_ACL_CVLAN_ACTION_POLICING_1,
};

/**
 * enum rtl837x_acl_svlan_action - S-VLAN (service VLAN) action type
 * @RTL837X_ACL_SVLAN_ACTION_INGRESS: assign svid to the S-VLAN of an ingress
 *	frame
 * @RTL837X_ACL_SVLAN_ACTION_EGRESS: use svid as the S-VLAN VID on egress
 * @RTL837X_ACL_SVLAN_ACTION_CVID: copy the C-VLAN VID into the S-VLAN VID
 * @RTL837X_ACL_SVLAN_ACTION_POLICING_2: use svid as the meter index for the
 *	third policer
 */
enum rtl837x_acl_svlan_action {
	RTL837X_ACL_SVLAN_ACTION_INGRESS = 0,
	RTL837X_ACL_SVLAN_ACTION_EGRESS,
	RTL837X_ACL_SVLAN_ACTION_CVID,
	RTL837X_ACL_SVLAN_ACTION_POLICING_2,
};

/**
 * enum rtl837x_acl_cact_ext - C-VLAN action extension
 * @RTL837X_ACL_CACT_EXT_VLAN_ONLY: apply only the C-VLAN VID action, keeping
 *	the egress tag format unchanged
 * @RTL837X_ACL_CACT_EXT_BOTH_VLAN_TAG: apply both the C-VLAN VID action and
 *	the egress C-tag format action
 * @RTL837X_ACL_CACT_EXT_TAG_ONLY: apply only the egress C-tag format action
 */
enum rtl837x_acl_cact_ext {
	RTL837X_ACL_CACT_EXT_VLAN_ONLY = 0,
	RTL837X_ACL_CACT_EXT_BOTH_VLAN_TAG,
	RTL837X_ACL_CACT_EXT_TAG_ONLY,
};

/**
 * enum rtl837x_acl_ctag_fmt - egress C-tag format
 * @RTL837X_ACL_CTAG_FMT_UNTAG: strip the C-tag on egress
 * @RTL837X_ACL_CTAG_FMT_TAG: send the frame with a C-tag
 * @RTL837X_ACL_CTAG_FMT_KEEP: keep the original tag format unchanged
 * @RTL837X_ACL_CTAG_FMT_KEEP_1P_RMK: keep the original tag and remark its
 *	802.1p priority
 */
enum rtl837x_acl_ctag_fmt {
	RTL837X_ACL_CTAG_FMT_UNTAG = 0,
	RTL837X_ACL_CTAG_FMT_TAG,
	RTL837X_ACL_CTAG_FMT_KEEP,
	RTL837X_ACL_CTAG_FMT_KEEP_1P_RMK,
};

/**
 * enum rtl837x_acl_rmk_act - remark action type
 * @RTL837X_ACL_RMK_ACT_1P: remark the 802.1p priority using rmk_val (0..7)
 * @RTL837X_ACL_RMK_ACT_DSCP: remark the IPv4 DSCP using rmk_val (0..63)
 */
enum rtl837x_acl_rmk_act {
	RTL837X_ACL_RMK_ACT_1P = 0,
	RTL837X_ACL_RMK_ACT_DSCP,
};

/**
 * enum rtl837x_acl_log_act - policing/logging index selection
 * @RTL837X_ACL_LOG_ACT_METER: meter_log_idx selects a shared meter (0..63)
 * @RTL837X_ACL_LOG_ACT_LOGGING: meter_log_idx selects a logging counter
 *	(0..31)
 */
enum rtl837x_acl_log_act {
	RTL837X_ACL_LOG_ACT_METER = 0,
	RTL837X_ACL_LOG_ACT_LOGGING,
};

/**
 * enum rtl837x_acl_bypass_act - ingress check bypass action bits
 * @RTL837X_ACL_BYPASS_ACT_STORM: skip ingress bandwidth/storm control
 * @RTL837X_ACL_BYPASS_ACT_STP_SRC_CHK: skip the STP source check
 * @RTL837X_ACL_BYPASS_ACT_IGR_VLAN_FLT: skip the ingress VLAN filter
 * @RTL837X_ACL_BYPASS_ACT_MASK: mask of all defined bypass bits
 */
enum rtl837x_acl_bypass_act {
	RTL837X_ACL_BYPASS_ACT_STORM = BIT(0),
	RTL837X_ACL_BYPASS_ACT_STP_SRC_CHK = BIT(1),
	RTL837X_ACL_BYPASS_ACT_IGR_VLAN_FLT = BIT(2),
	RTL837X_ACL_BYPASS_ACT_MASK = GENMASK(2, 0),
};

struct rtl837x_acl_template {
	u8 field[RTL837X_ACL_TEMPLATE_FIELD_COUNT];
};

/**
 * struct rtl837x_acl_rule_bits - rule match values
 * @template_idx: ACL template selector (0..RTL837X_ACL_TEMPLATE_COUNT - 1)
 * @tag_pppoe: bitmask of &enum rtl837x_acl_tag_flag
 * @l3_fmt: L3 frame format, see &enum rtl837x_acl_l3_fmt
 * @l4_fmt: L4 frame format, see &enum rtl837x_acl_l4_fmt
 * @active_port_mask: 10-bit ingress port match field. The hardware compares
 *	it against the one-hot ingress port vector: with care bit 0 the port
 *	bit is ignored, with care bit 1 and data bit 0 the ingress port must
 *	not be that port, and with care bit 1 and data bit 1 it must be that
 *	port. Use rtl837x_acl_rule_set_active_ports() to program a port set.
 * @field: eight 16-bit fields decoded according to the selected template
 */
struct rtl837x_acl_rule_bits {
	u8 template_idx;
	enum rtl837x_acl_tag_flag tag_pppoe;
	enum rtl837x_acl_l3_fmt l3_fmt;
	enum rtl837x_acl_l4_fmt l4_fmt;
	u16 active_port_mask;
	u16 field[RTL837X_ACL_TEMPLATE_FIELD_COUNT];
};

/**
 * struct rtl837x_acl_rule - complete ACL rule
 * @data: match values and template selector
 * @care: match masks selecting which data bits must match
 * @valid: rule valid bit
 */
struct rtl837x_acl_rule {
	struct rtl837x_acl_rule_bits data;
	struct rtl837x_acl_rule_bits care;
	bool valid;
};

/**
 * rtl837x_acl_rule_set_active_ports() - restrict a rule to ingress ports
 * @rule: rule to update
 * @ports: bitmask of ingress ports on which the rule may match
 *
 * The hardware active port field is compared against the one-hot ingress
 * port vector, so an allowed port bit must be left as don't-care while
 * every disallowed port must be compared as zero. Active port bits are
 * therefore programmed as care=0 (data is ignored) and inactive port bits
 * as care=1, data=0.
 */
static inline void
rtl837x_acl_rule_set_active_ports(struct rtl837x_acl_rule *rule, u16 ports)
{
	ports &= RTL837X_ACL_PORT_MASK_MAX;
	rule->data.active_port_mask = 0;
	rule->care.active_port_mask = (~ports) & RTL837X_ACL_PORT_MASK_MAX;
}

/**
 * struct rtl837x_acl_action - ACL action payload
 * @enable: bitmask of &enum rtl837x_acl_act_enable
 * @invert: invert the rule match result (ACL_ACT_CTRL.NOT)
 * @cact: CVLAN action type, see &enum rtl837x_acl_cvlan_action
 * @cact_ext: CVLAN action extension, see &enum rtl837x_acl_cact_ext
 * @cvid: CVLAN VID, 12-bit value (0..0xfff)
 * @tag_fmt: CTAG format, see &enum rtl837x_acl_ctag_fmt
 * @sact: SVLAN action type, see &enum rtl837x_acl_svlan_action
 * @svid: SVLAN VID, 12-bit value (0..0xfff)
 * @pri: priority value, 0..7
 * @rmk_act: remark type, see &enum rtl837x_acl_rmk_act
 * @rmk_val: remark value, 0..7 for 1P remark, 0..63 for DSCP remark
 * @log_act: meter or logging counter selection, see
 *	&enum rtl837x_acl_log_act
 * @meter_log_idx: meter or logging counter index, 0..63 for a meter index,
 *	0..31 for a logging counter index (6 bits)
 * @fwd_port_mask: forward action port mask, 10 bits (ports 0..9)
 * @fwd_act: forward action, see &enum rtl837x_acl_fwd_action
 * @fwd_act_ext: forward action extension (isolation) flag
 * @acl_int: assert the ACL interrupt
 * @gpio_en: enable the ACL GPIO output
 * @gpio_pin: ACL GPIO pin index, 0..3
 * @bypass_act: bitmask of &enum rtl837x_acl_bypass_act
 *
 * @enable selects which parts of the action are applied and @invert inverts
 * the rule match. The remaining fields are the action payload and use the
 * enums above where applicable.
 */
struct rtl837x_acl_action {
	enum rtl837x_acl_act_enable enable;
	bool invert;

	enum rtl837x_acl_cvlan_action cact;
	enum rtl837x_acl_cact_ext cact_ext;
	u16 cvid;
	enum rtl837x_acl_ctag_fmt tag_fmt;
	enum rtl837x_acl_svlan_action sact;
	u16 svid;

	u8 pri;
	enum rtl837x_acl_rmk_act rmk_act;
	u8 rmk_val;
	enum rtl837x_acl_log_act log_act;
	u8 meter_log_idx;

	u16 fwd_port_mask;
	enum rtl837x_acl_fwd_action fwd_act;
	bool fwd_act_ext;
	bool acl_int;
	bool gpio_en;
	u8 gpio_pin;
	enum rtl837x_acl_bypass_act bypass_act;
};

/* ACL engine initialization and table reset */
int rtl837x_acl_init(struct realtek_priv *priv);
int rtl837x_acl_table_reset(struct realtek_priv *priv);

/* ACL rule table access */
int rtl837x_acl_rule_get(struct realtek_priv *priv, u8 index,
			 struct rtl837x_acl_rule *rule);
int rtl837x_acl_rule_set(struct realtek_priv *priv, u8 index,
			 const struct rtl837x_acl_rule *rule);
int rtl837x_acl_rule_del(struct realtek_priv *priv, u8 index);
int rtl837x_acl_rule_del_all(struct realtek_priv *priv);

/* ACL action table access */
int rtl837x_acl_action_get(struct realtek_priv *priv, u8 index,
			   struct rtl837x_acl_action *action);
int rtl837x_acl_action_set(struct realtek_priv *priv, u8 index,
			   const struct rtl837x_acl_action *action);

/* Per-port ACL controls */
int rtl837x_acl_port_set_enable(struct realtek_priv *priv, u8 port,
				bool enable);
int rtl837x_acl_port_get_enable(struct realtek_priv *priv, u8 port,
				bool *enable);
int rtl837x_acl_port_set_unmatch_permit(struct realtek_priv *priv, u8 port,
					bool permit);
int rtl837x_acl_port_get_unmatch_permit(struct realtek_priv *priv, u8 port,
					bool *permit);

/* ACL template and field selector configuration */
int rtl837x_acl_template_get(struct realtek_priv *priv, u8 index,
			     struct rtl837x_acl_template *tpl);
int rtl837x_acl_template_set(struct realtek_priv *priv, u8 index,
			     const struct rtl837x_acl_template *tpl);

int rtl837x_acl_field_sel_get(struct realtek_priv *priv, u8 index,
			      enum rtl837x_acl_field_sel_format *format,
			      u8 *offset);
int rtl837x_acl_field_sel_set(struct realtek_priv *priv, u8 index,
			      enum rtl837x_acl_field_sel_format format,
			      u8 offset);

/* VID, IP and L4 port range check tables */
int rtl837x_acl_vid_range_get(struct realtek_priv *priv, u8 index,
			      enum rtl837x_acl_vid_range_type *type,
			      u16 *upper_vid, u16 *lower_vid);
int rtl837x_acl_vid_range_set(struct realtek_priv *priv, u8 index,
			      enum rtl837x_acl_vid_range_type type,
			      u16 upper_vid, u16 lower_vid);

int rtl837x_acl_ip_range_get(struct realtek_priv *priv, u8 index,
			     enum rtl837x_acl_ip_range_type *type,
			     u32 *upper_ip, u32 *lower_ip);
int rtl837x_acl_ip_range_set(struct realtek_priv *priv, u8 index,
			     enum rtl837x_acl_ip_range_type type,
			     u32 upper_ip, u32 lower_ip);

int rtl837x_acl_port_range_get(struct realtek_priv *priv, u8 index,
			       enum rtl837x_acl_port_range_type *type,
			       u16 *upper_port, u16 *lower_port);
int rtl837x_acl_port_range_set(struct realtek_priv *priv, u8 index,
			       enum rtl837x_acl_port_range_type type,
			       u16 upper_port, u16 lower_port);

#endif /* _RTL837X_ACL_H */
