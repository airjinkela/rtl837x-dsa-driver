// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Copyright (C) 2025 StarField Xu <air_jinkela@163.com>
 */
#include <linux/bitfield.h>
#include <linux/bitops.h>
#include <linux/string.h>

#include "rtl837x.h"
#include "rtl837x_acl.h"
#include "rtl837x_table.h"

/* ACL control, port and template registers */
#define RTL837X_ACL_CTRL_REG				0x4810
#define   RTL837X_ACL_CTRL_TABLE_RST_MASK		BIT(0)
#define RTL837X_ACL_PORT_EN_REG				0x4818
#define   RTL837X_ACL_PORT_EN_MASK			GENMASK(9, 0)
#define RTL837X_ACL_PORT_UNMATCH_PERMIT_REG		0x481C
#define   RTL837X_ACL_PORT_UNMATCH_PERMIT_MASK		GENMASK(9, 0)
#define RTL837X_ACL_TEMPLATE_CTRL_REG(_i)		(0x4820 + ((_i) << 3))
#define RTL837X_ACL_ACT_CTRL_REG(_i)			(0x4848 + ((_i) << 2))
#define   RTL837X_ACL_ACT_CTRL_ENABLE_MASK		GENMASK(7, 0)
#define   RTL837X_ACL_ACT_CTRL_NOT_MASK			BIT(8)
/*
 * Unused rule entries must keep the hardware reset value 0xff.  An entry
 * with ACL_ACT_CTRL == 0 is joined to the previous rule as an AND
 * continuation, so leaving an empty entry at zero stops the preceding rule
 * from matching anything.
 */
#define   RTL837X_ACL_ACT_CTRL_OFF			RTL837X_ACL_ACT_CTRL_ENABLE_MASK

/* User-defined field selectors */
#define RTL837X_ACL_FIELD_SEL_REG(_i)			(0x6F58 + ((_i) << 2))
#define   RTL837X_ACL_FIELD_SEL_FORMAT_MASK		GENMASK(2, 0)
#define   RTL837X_ACL_FIELD_SEL_OFFSET_MASK		GENMASK(10, 3)

/* VID, IP and L4 port range check tables */
#define RTL837X_ACL_VID_RANGE_REG(_i)			(0x49D0 + ((_i) << 2))
#define   RTL837X_ACL_VID_RANGE_TYPE_MASK		GENMASK(1, 0)
#define   RTL837X_ACL_VID_RANGE_LOWER_MASK		GENMASK(13, 2)
#define   RTL837X_ACL_VID_RANGE_UPPER_MASK		GENMASK(25, 14)
#define RTL837X_ACL_IP_RANGE_REG(_i)			(0x4A10 + ((_i) * 12))
#define   RTL837X_ACL_IP_RANGE_TYPE_MASK		GENMASK(2, 0)
#define RTL837X_ACL_IP_RANGE_UPPER_REG(_i)		(RTL837X_ACL_IP_RANGE_REG(_i) + 4)
#define RTL837X_ACL_IP_RANGE_LOWER_REG(_i)		(RTL837X_ACL_IP_RANGE_REG(_i) + 8)
#define RTL837X_ACL_PORT_RANGE_REG(_i)			(0x4AD0 + ((_i) << 3))
#define   RTL837X_ACL_PORT_RANGE_TYPE_MASK		GENMASK(1, 0)
#define RTL837X_ACL_PORT_RANGE_BOUNDS_REG(_i)		(RTL837X_ACL_PORT_RANGE_REG(_i) + 4)
#define   RTL837X_ACL_PORT_RANGE_LOWER_MASK		GENMASK(15, 0)
#define   RTL837X_ACL_PORT_RANGE_UPPER_MASK		GENMASK(31, 16)

/* ACL rule table addresses: type 0 is the care half, type 1 the data half */
#define RTL837X_ACL_RULE_CARE_ADDR(_idx)		((u16)(_idx))
#define RTL837X_ACL_RULE_DATA_ADDR(_idx)		((u16)(BIT(7) | (_idx)))
#define RTL837X_ACL_RULE_WORDS				5

/* ACL rule_info fields, stored in the last word of each half */
#define RTL837X_ACL_RULE_TEMPLATE_MASK			GENMASK(2, 0)
#define RTL837X_ACL_RULE_TAG_MASK			GENMASK(5, 3)
#define RTL837X_ACL_RULE_L3_FMT_MASK			GENMASK(7, 6)
#define RTL837X_ACL_RULE_L4_FMT_MASK			GENMASK(10, 8)
#define RTL837X_ACL_RULE_ACTIVE_PMSK_MASK		GENMASK(20, 11)
#define RTL837X_ACL_RULE_VALID_MASK			BIT(21)

/* ACL action table, three words */
#define RTL837X_ACL_ACTION_WORDS			3
#define RTL837X_ACL_ACT_CACT_MASK			GENMASK(1, 0)
#define RTL837X_ACL_ACT_CACT_EXT_MASK			GENMASK(3, 2)
#define RTL837X_ACL_ACT_CVID_MASK			GENMASK(15, 4)
#define RTL837X_ACL_ACT_TAG_FMT_MASK			GENMASK(17, 16)
#define RTL837X_ACL_ACT_SACT_MASK			GENMASK(19, 18)
#define RTL837X_ACL_ACT_SVID_MASK			GENMASK(31, 20)

#define RTL837X_ACL_ACT_PRI_MASK			GENMASK(2, 0)
#define RTL837X_ACL_ACT_RMK_ACT_MASK			BIT(3)
#define RTL837X_ACL_ACT_RMK_VAL_MASK			GENMASK(9, 4)
#define RTL837X_ACL_ACT_METER_IDX_MASK			GENMASK(15, 10)
#define RTL837X_ACL_ACT_LOG_ACT_MASK			BIT(16)
#define RTL837X_ACL_ACT_FWD_ACT_MASK			GENMASK(19, 17)
#define RTL837X_ACL_ACT_FWD_ACT_EXT_MASK		BIT(20)
#define RTL837X_ACL_ACT_FWD_PMSK_MASK			GENMASK(30, 21)
#define RTL837X_ACL_ACT_ACL_INT_MASK			BIT(31)

#define RTL837X_ACL_ACT_GPIO_PIN_MASK			GENMASK(3, 0)
#define RTL837X_ACL_ACT_GPIO_EN_MASK			BIT(4)
#define RTL837X_ACL_ACT_BYPASS_MASK			GENMASK(7, 5)

static const u8 rtl837x_acl_default_templates[RTL837X_ACL_TEMPLATE_COUNT]
					     [RTL837X_ACL_TEMPLATE_FIELD_COUNT] = {
	{
		RTL837X_ACL_DMAC0, RTL837X_ACL_DMAC1,
		RTL837X_ACL_DMAC2, RTL837X_ACL_SMAC0,
		RTL837X_ACL_SMAC1, RTL837X_ACL_SMAC2,
		RTL837X_ACL_ETHERTYPE, RTL837X_ACL_FIELD_SELECT15,
	},
	{
		RTL837X_ACL_IP4SIP0, RTL837X_ACL_IP4SIP1,
		RTL837X_ACL_IP4DIP0, RTL837X_ACL_IP4DIP1,
		RTL837X_ACL_IPTOSPROTO, RTL837X_ACL_L4SPORT,
		RTL837X_ACL_L4DPORT, RTL837X_ACL_FIELD_SELECT00,
	},
	{
		RTL837X_ACL_IP4DIP0, RTL837X_ACL_IP4DIP1,
		RTL837X_ACL_FIELD_SELECT03, RTL837X_ACL_FIELD_SELECT04,
		RTL837X_ACL_FIELD_SELECT05, RTL837X_ACL_FIELD_SELECT06,
		RTL837X_ACL_FIELD_SELECT07, RTL837X_ACL_FIELD_SELECT08,
	},
	{
		RTL837X_ACL_IP4SIP0, RTL837X_ACL_IP4SIP1,
		RTL837X_ACL_FIELD_SELECT09, RTL837X_ACL_FIELD_SELECT10,
		RTL837X_ACL_FIELD_SELECT11, RTL837X_ACL_FIELD_SELECT12,
		RTL837X_ACL_FIELD_SELECT13, RTL837X_ACL_FIELD_SELECT14,
	},
	{
		RTL837X_ACL_VIDRANGE, RTL837X_ACL_IPRANGE,
		RTL837X_ACL_PORTRANGE, RTL837X_ACL_CTAG,
		RTL837X_ACL_STAG, RTL837X_ACL_FIELD_SELECT01,
		RTL837X_ACL_FIELD_SELECT02, RTL837X_ACL_FIELD_VALID,
	},
};

/**
 * rtl837x_acl_field_type_valid() - check whether a template field type is valid
 * @type: ACL field type to validate
 *
 * Return: true if @type names a field the hardware understands, false otherwise.
 */
static bool rtl837x_acl_field_type_valid(u8 type)
{
	if (type <= RTL837X_ACL_CTAG)
		return true;
	if (type >= RTL837X_ACL_IP4SIP0 && type <= RTL837X_ACL_IP4DIP1)
		return true;
	if (type >= RTL837X_ACL_VIDRANGE && type <= RTL837X_ACL_L4DPORT)
		return true;
	if (type >= RTL837X_ACL_FIELD_SELECT00 &&
	    type <= RTL837X_ACL_FIELD_SELECT15)
		return true;

	return false;
}

/**
 * rtl837x_acl_pack_fields() - pack four template field types into a register
 * @field: array of at least four field type bytes
 *
 * Return: the packed 32-bit register value.
 */
static u32 rtl837x_acl_pack_fields(const u8 *field)
{
	u32 val = 0;
	int i;

	for (i = 0; i < 4; i++)
		val |= (u32)field[i] << (i * 8);

	return val;
}

/**
 * rtl837x_acl_unpack_fields() - unpack a template register into field types
 * @val: raw 32-bit register value
 * @field: output array for four field type bytes
 */
static void rtl837x_acl_unpack_fields(u32 val, u8 *field)
{
	int i;

	for (i = 0; i < 4; i++)
		field[i] = (u8)((val >> (i * 8)) & 0xff);
}

/**
 * rtl837x_acl_rule_to_raw() - encode a rule into hardware care/data words
 * @rule: rule to encode
 * @care: output care words, RTL837X_ACL_RULE_WORDS entries
 * @data: output data words, RTL837X_ACL_RULE_WORDS entries
 *
 * Hardware stores each match bit as two masks (must be zero / must be one).
 * The conversion matches the vendor DAL, so a rule written by this driver
 * matches what the vendor API would program.
 */
static void rtl837x_acl_rule_to_raw(const struct rtl837x_acl_rule *rule,
				    u32 *care, u32 *data)
{
	u32 user_care[RTL837X_ACL_RULE_WORDS] = {};
	u32 user_data[RTL837X_ACL_RULE_WORDS] = {};
	int i;

	user_data[4] =
		FIELD_PREP(RTL837X_ACL_RULE_TEMPLATE_MASK,
			   rule->data.template_idx) |
		FIELD_PREP(RTL837X_ACL_RULE_TAG_MASK, rule->data.tag_pppoe) |
		FIELD_PREP(RTL837X_ACL_RULE_L3_FMT_MASK, rule->data.l3_fmt) |
		FIELD_PREP(RTL837X_ACL_RULE_L4_FMT_MASK, rule->data.l4_fmt) |
		FIELD_PREP(RTL837X_ACL_RULE_ACTIVE_PMSK_MASK,
			   rule->data.active_port_mask);

	/* The template index is always matched in full */
	user_care[4] =
		RTL837X_ACL_RULE_TEMPLATE_MASK |
		FIELD_PREP(RTL837X_ACL_RULE_TAG_MASK, rule->care.tag_pppoe) |
		FIELD_PREP(RTL837X_ACL_RULE_L3_FMT_MASK, rule->care.l3_fmt) |
		FIELD_PREP(RTL837X_ACL_RULE_L4_FMT_MASK, rule->care.l4_fmt) |
		FIELD_PREP(RTL837X_ACL_RULE_ACTIVE_PMSK_MASK,
			   rule->care.active_port_mask);

	for (i = 0; i < RTL837X_ACL_TEMPLATE_FIELD_COUNT; i++) {
		if (i & 1) {
			user_data[i / 2] |= (u32)rule->data.field[i] << 16;
			user_care[i / 2] |= (u32)rule->care.field[i] << 16;
		} else {
			user_data[i / 2] = rule->data.field[i];
			user_care[i / 2] = rule->care.field[i];
		}
	}

	for (i = 0; i < RTL837X_ACL_RULE_WORDS; i++) {
		u32 c = user_care[i];
		u32 d = user_data[i];

		care[i] = ~c | ~d;
		data[i] = ~c | d;
	}

	if (rule->valid)
		data[4] |= RTL837X_ACL_RULE_VALID_MASK;
	else
		data[4] &= ~RTL837X_ACL_RULE_VALID_MASK;
}

/**
 * rtl837x_acl_rule_from_raw() - decode hardware care/data words into a rule
 * @care: raw care words, RTL837X_ACL_RULE_WORDS entries
 * @data: raw data words, RTL837X_ACL_RULE_WORDS entries
 * @rule: decoded rule
 */
static void rtl837x_acl_rule_from_raw(const u32 *care, const u32 *data,
				      struct rtl837x_acl_rule *rule)
{
	u32 user_care[RTL837X_ACL_RULE_WORDS];
	u32 user_data[RTL837X_ACL_RULE_WORDS];
	int i;

	for (i = 0; i < RTL837X_ACL_RULE_WORDS; i++) {
		user_data[i] = data[i];
		user_care[i] = care[i] ^ data[i];
	}

	rule->valid = FIELD_GET(RTL837X_ACL_RULE_VALID_MASK, data[4]);

	rule->data.template_idx =
		FIELD_GET(RTL837X_ACL_RULE_TEMPLATE_MASK, user_data[4]);
	rule->data.tag_pppoe =
		(enum rtl837x_acl_tag_flag)
		FIELD_GET(RTL837X_ACL_RULE_TAG_MASK, user_data[4]);
	rule->data.l3_fmt =
		(enum rtl837x_acl_l3_fmt)
		FIELD_GET(RTL837X_ACL_RULE_L3_FMT_MASK, user_data[4]);
	rule->data.l4_fmt =
		(enum rtl837x_acl_l4_fmt)
		FIELD_GET(RTL837X_ACL_RULE_L4_FMT_MASK, user_data[4]);
	rule->data.active_port_mask =
		FIELD_GET(RTL837X_ACL_RULE_ACTIVE_PMSK_MASK, user_data[4]);

	rule->care.template_idx =
		FIELD_GET(RTL837X_ACL_RULE_TEMPLATE_MASK, user_care[4]);
	rule->care.tag_pppoe =
		(enum rtl837x_acl_tag_flag)
		FIELD_GET(RTL837X_ACL_RULE_TAG_MASK, user_care[4]);
	rule->care.l3_fmt =
		(enum rtl837x_acl_l3_fmt)
		FIELD_GET(RTL837X_ACL_RULE_L3_FMT_MASK, user_care[4]);
	rule->care.l4_fmt =
		(enum rtl837x_acl_l4_fmt)
		FIELD_GET(RTL837X_ACL_RULE_L4_FMT_MASK, user_care[4]);
	rule->care.active_port_mask =
		FIELD_GET(RTL837X_ACL_RULE_ACTIVE_PMSK_MASK, user_care[4]);

	for (i = 0; i < RTL837X_ACL_TEMPLATE_FIELD_COUNT; i++) {
		if (i & 1) {
			rule->data.field[i] = (u16)(user_data[i / 2] >> 16);
			rule->care.field[i] = (u16)(user_care[i / 2] >> 16);
		} else {
			rule->data.field[i] = (u16)(user_data[i / 2] & 0xffff);
			rule->care.field[i] = (u16)(user_care[i / 2] & 0xffff);
		}
	}
}

/**
 * rtl837x_acl_action_to_raw() - encode an ACL action into action table words
 * @action: action to encode
 * @raw: output array, RTL837X_ACL_ACTION_WORDS entries
 */
static void rtl837x_acl_action_to_raw(const struct rtl837x_acl_action *action,
				      u32 *raw)
{
	raw[0] = FIELD_PREP(RTL837X_ACL_ACT_CACT_MASK, action->cact) |
		 FIELD_PREP(RTL837X_ACL_ACT_CACT_EXT_MASK, action->cact_ext) |
		 FIELD_PREP(RTL837X_ACL_ACT_CVID_MASK, action->cvid) |
		 FIELD_PREP(RTL837X_ACL_ACT_TAG_FMT_MASK, action->tag_fmt) |
		 FIELD_PREP(RTL837X_ACL_ACT_SACT_MASK, action->sact) |
		 FIELD_PREP(RTL837X_ACL_ACT_SVID_MASK, action->svid);

	raw[1] = FIELD_PREP(RTL837X_ACL_ACT_PRI_MASK, action->pri) |
		 FIELD_PREP(RTL837X_ACL_ACT_RMK_ACT_MASK, action->rmk_act) |
		 FIELD_PREP(RTL837X_ACL_ACT_RMK_VAL_MASK, action->rmk_val) |
		 FIELD_PREP(RTL837X_ACL_ACT_METER_IDX_MASK,
			    action->meter_log_idx) |
		 FIELD_PREP(RTL837X_ACL_ACT_LOG_ACT_MASK, action->log_act) |
		 FIELD_PREP(RTL837X_ACL_ACT_FWD_ACT_MASK, action->fwd_act) |
		 FIELD_PREP(RTL837X_ACL_ACT_FWD_ACT_EXT_MASK,
			    action->fwd_act_ext) |
		 FIELD_PREP(RTL837X_ACL_ACT_FWD_PMSK_MASK,
			    action->fwd_port_mask) |
		 FIELD_PREP(RTL837X_ACL_ACT_ACL_INT_MASK, action->acl_int);

	raw[2] = FIELD_PREP(RTL837X_ACL_ACT_GPIO_PIN_MASK,
			    action->gpio_en ? action->gpio_pin : 0) |
		 FIELD_PREP(RTL837X_ACL_ACT_GPIO_EN_MASK, action->gpio_en) |
		 FIELD_PREP(RTL837X_ACL_ACT_BYPASS_MASK, action->bypass_act);
}

/**
 * rtl837x_acl_action_from_raw() - decode action table words into an action
 * @raw: raw action words, RTL837X_ACL_ACTION_WORDS entries
 * @action: decoded action
 */
static void rtl837x_acl_action_from_raw(const u32 *raw,
					struct rtl837x_acl_action *action)
{
	action->cact = (enum rtl837x_acl_cvlan_action)
		FIELD_GET(RTL837X_ACL_ACT_CACT_MASK, raw[0]);
	action->cact_ext = (enum rtl837x_acl_cact_ext)
		FIELD_GET(RTL837X_ACL_ACT_CACT_EXT_MASK, raw[0]);
	action->cvid = FIELD_GET(RTL837X_ACL_ACT_CVID_MASK, raw[0]);
	action->tag_fmt = (enum rtl837x_acl_ctag_fmt)
		FIELD_GET(RTL837X_ACL_ACT_TAG_FMT_MASK, raw[0]);
	action->sact = (enum rtl837x_acl_svlan_action)
		FIELD_GET(RTL837X_ACL_ACT_SACT_MASK, raw[0]);
	action->svid = FIELD_GET(RTL837X_ACL_ACT_SVID_MASK, raw[0]);

	action->pri = FIELD_GET(RTL837X_ACL_ACT_PRI_MASK, raw[1]);
	action->rmk_act = (enum rtl837x_acl_rmk_act)
		FIELD_GET(RTL837X_ACL_ACT_RMK_ACT_MASK, raw[1]);
	action->rmk_val = FIELD_GET(RTL837X_ACL_ACT_RMK_VAL_MASK, raw[1]);
	action->meter_log_idx =
		FIELD_GET(RTL837X_ACL_ACT_METER_IDX_MASK, raw[1]);
	action->log_act = (enum rtl837x_acl_log_act)
		FIELD_GET(RTL837X_ACL_ACT_LOG_ACT_MASK, raw[1]);
	action->fwd_act = (enum rtl837x_acl_fwd_action)
		FIELD_GET(RTL837X_ACL_ACT_FWD_ACT_MASK, raw[1]);
	action->fwd_act_ext =
		!!FIELD_GET(RTL837X_ACL_ACT_FWD_ACT_EXT_MASK, raw[1]);
	action->fwd_port_mask =
		FIELD_GET(RTL837X_ACL_ACT_FWD_PMSK_MASK, raw[1]);
	action->acl_int = FIELD_GET(RTL837X_ACL_ACT_ACL_INT_MASK, raw[1]);

	action->gpio_pin = FIELD_GET(RTL837X_ACL_ACT_GPIO_PIN_MASK, raw[2]);
	action->gpio_en = FIELD_GET(RTL837X_ACL_ACT_GPIO_EN_MASK, raw[2]);
	action->bypass_act = (enum rtl837x_acl_bypass_act)
		FIELD_GET(RTL837X_ACL_ACT_BYPASS_MASK, raw[2]);
}

/**
 * rtl837x_acl_table_reset() - reset the ACL rule and action tables
 * @priv: driver context
 *
 * Return: 0 on success, or a negative error code on failure.
 */
int rtl837x_acl_table_reset(struct realtek_priv *priv)
{
	return regmap_set_bits(priv->map, RTL837X_ACL_CTRL_REG,
				  RTL837X_ACL_CTRL_TABLE_RST_MASK);
}

/**
 * rtl837x_acl_rule_del_all() - delete all ACL rules and actions
 * @priv: driver context
 *
 * Resets the ACL rule and action tables and restores every per-rule action
 * control register to its off value so no empty entry is chained to the
 * preceding rule.
 *
 * Return: 0 on success, or a negative error code on failure.
 */
int rtl837x_acl_rule_del_all(struct realtek_priv *priv)
{
	int ret;
	int i;

	ret = rtl837x_acl_table_reset(priv);
	if (ret)
		return ret;

	for (i = 0; i < RTL837X_ACL_RULE_COUNT; i++) {
		ret = regmap_write(priv->map, RTL837X_ACL_ACT_CTRL_REG(i),
				   RTL837X_ACL_ACT_CTRL_OFF);
		if (ret)
			return ret;
	}

	return 0;
}

/**
 * rtl837x_acl_init() - initialize the ACL engine
 * @priv: driver context
 *
 * Clears the ACL tables, programs the default templates and enables ACL on
 * all available ports with unmatched frames permitted.
 *
 * Return: 0 on success, or a negative error code on failure.
 */
int rtl837x_acl_init(struct realtek_priv *priv)
{
	struct rtl837x_acl_template tpl;
	unsigned int ports;
	u32 port_mask;
	int ret;
	int i;

	ret = rtl837x_acl_rule_del_all(priv);
	if (ret)
		return ret;

	for (i = 0; i < RTL837X_ACL_TEMPLATE_COUNT; i++) {
		memcpy(tpl.field, rtl837x_acl_default_templates[i],
		       sizeof(tpl.field));
		ret = rtl837x_acl_template_set(priv, i, &tpl);
		if (ret)
			return ret;
	}

	ports = priv->num_ports;
	if (ports > RTL837X_ACL_PORT_COUNT)
		ports = RTL837X_ACL_PORT_COUNT;
	port_mask = BIT(ports) - 1;

	ret = regmap_update_bits(priv->map, RTL837X_ACL_PORT_EN_REG,
				 RTL837X_ACL_PORT_EN_MASK, port_mask);
	if (ret)
		return ret;

	return regmap_update_bits(priv->map,
				  RTL837X_ACL_PORT_UNMATCH_PERMIT_REG,
				  RTL837X_ACL_PORT_UNMATCH_PERMIT_MASK,
				  port_mask);
}

/**
 * rtl837x_acl_rule_get() - read an ACL rule from the rule table
 * @priv: driver context
 * @index: rule index, 0..RTL837X_ACL_RULE_COUNT - 1
 * @rule: output rule
 *
 * Return: 0 on success, -EINVAL for an invalid argument, or a negative
 * error code on table access failure.
 */
int rtl837x_acl_rule_get(struct realtek_priv *priv, u8 index,
			 struct rtl837x_acl_rule *rule)
{
	u32 care[RTL837X_ACL_RULE_WORDS];
	u32 data[RTL837X_ACL_RULE_WORDS];
	u16 addr;
	int ret;

	if (!rule || index >= RTL837X_ACL_RULE_COUNT)
		return -EINVAL;

	addr = RTL837X_ACL_RULE_CARE_ADDR(index);
	ret = rtl837x_ita_execute(priv, RTL837X_TABLE_ACL_RULE,
				  RTL837X_TABLE_OPERA_READ, &addr, 0, 0,
				  care, ARRAY_SIZE(care));
	if (ret)
		return ret;

	addr = RTL837X_ACL_RULE_DATA_ADDR(index);
	ret = rtl837x_ita_execute(priv, RTL837X_TABLE_ACL_RULE,
				  RTL837X_TABLE_OPERA_READ, &addr, 0, 0,
				  data, ARRAY_SIZE(data));
	if (ret)
		return ret;

	rtl837x_acl_rule_from_raw(care, data, rule);

	return 0;
}

/**
 * rtl837x_acl_rule_set() - write an ACL rule to the rule table
 * @priv: driver context
 * @index: rule index, 0..RTL837X_ACL_RULE_COUNT - 1
 * @rule: rule to write
 *
 * The rule is invalidated first, then the care and data halves are written,
 * and finally the valid bit is set again when requested.
 *
 * Return: 0 on success, -EINVAL for an invalid rule, or a negative error
 * code on table access failure.
 */
int rtl837x_acl_rule_set(struct realtek_priv *priv, u8 index,
			 const struct rtl837x_acl_rule *rule)
{
	u32 care[RTL837X_ACL_RULE_WORDS];
	u32 data[RTL837X_ACL_RULE_WORDS];
	u16 addr;
	int ret;

	if (!rule || index >= RTL837X_ACL_RULE_COUNT ||
	    rule->data.template_idx >= RTL837X_ACL_TEMPLATE_COUNT)
		return -EINVAL;

	rtl837x_acl_rule_to_raw(rule, care, data);

	/* Invalidate first so a stale care/data pair is never active. */
	data[4] &= ~RTL837X_ACL_RULE_VALID_MASK;
	addr = RTL837X_ACL_RULE_DATA_ADDR(index);
	ret = rtl837x_ita_execute(priv, RTL837X_TABLE_ACL_RULE,
				  RTL837X_TABLE_OPERA_WRITE, &addr, 0, 0,
				  data, ARRAY_SIZE(data));
	if (ret)
		return ret;

	addr = RTL837X_ACL_RULE_CARE_ADDR(index);
	ret = rtl837x_ita_execute(priv, RTL837X_TABLE_ACL_RULE,
				  RTL837X_TABLE_OPERA_WRITE, &addr, 0, 0,
				  care, ARRAY_SIZE(care));
	if (ret)
		return ret;
	if (!rule->valid)
		return 0;

	data[4] |= RTL837X_ACL_RULE_VALID_MASK;

	addr = RTL837X_ACL_RULE_DATA_ADDR(index);
	return rtl837x_ita_execute(priv, RTL837X_TABLE_ACL_RULE,
				   RTL837X_TABLE_OPERA_WRITE, &addr, 0, 0,
				   data, ARRAY_SIZE(data));
}

/**
 * rtl837x_acl_rule_del() - delete an ACL rule and its action
 * @priv: driver context
 * @index: rule index, 0..RTL837X_ACL_RULE_COUNT - 1
 *
 * Return: 0 on success, or a negative error code on failure.
 */
int rtl837x_acl_rule_del(struct realtek_priv *priv, u8 index)
{
	struct rtl837x_acl_action action = {};
	struct rtl837x_acl_rule rule = {};
	int ret;

	if (index >= RTL837X_ACL_RULE_COUNT)
		return -EINVAL;

	ret = rtl837x_acl_rule_set(priv, index, &rule);
	if (ret)
		return ret;

	ret = rtl837x_acl_action_set(priv, index, &action);
	if (ret)
		return ret;

	return regmap_write(priv->map, RTL837X_ACL_ACT_CTRL_REG(index),
			    RTL837X_ACL_ACT_CTRL_OFF);
}

/**
 * rtl837x_acl_action_get() - read the action for a rule index
 * @priv: driver context
 * @index: rule index, 0..RTL837X_ACL_RULE_COUNT - 1
 * @action: output action
 *
 * Return: 0 on success, -EINVAL for an invalid argument, or a negative
 * error code on failure.
 */
int rtl837x_acl_action_get(struct realtek_priv *priv, u8 index,
			   struct rtl837x_acl_action *action)
{
	u32 raw[RTL837X_ACL_ACTION_WORDS];
	u32 ctrl;
	u16 addr;
	int ret;

	if (!action || index >= RTL837X_ACL_RULE_COUNT)
		return -EINVAL;

	addr = index;
	ret = rtl837x_ita_execute(priv, RTL837X_TABLE_ACL_ACT,
				  RTL837X_TABLE_OPERA_READ, &addr, 0, 0,
				  raw, ARRAY_SIZE(raw));
	if (ret)
		return ret;

	ret = regmap_read(priv->map, RTL837X_ACL_ACT_CTRL_REG(index), &ctrl);
	if (ret)
		return ret;

	rtl837x_acl_action_from_raw(raw, action);
	action->enable = FIELD_GET(RTL837X_ACL_ACT_CTRL_ENABLE_MASK, ctrl);
	action->invert = FIELD_GET(RTL837X_ACL_ACT_CTRL_NOT_MASK, ctrl);

	return 0;
}

/**
 * rtl837x_acl_action_set() - program the action for a rule index
 * @priv: driver context
 * @index: rule index, 0..RTL837X_ACL_RULE_COUNT - 1
 * @action: action to program
 *
 * The action control register is cleared while the action payload is
 * replaced, then restored with the requested enable and invert bits.
 *
 * Return: 0 on success, or a negative error code on failure.
 */
int rtl837x_acl_action_set(struct realtek_priv *priv, u8 index,
			   const struct rtl837x_acl_action *action)
{
	u32 raw[RTL837X_ACL_ACTION_WORDS];
	u32 ctrl;
	u16 addr;
	int ret;

	if (!action || index >= RTL837X_ACL_RULE_COUNT)
		return -EINVAL;

	rtl837x_acl_action_to_raw(action, raw);

	/* Keep the rule disabled while the action payload is replaced. */
	ret = regmap_write(priv->map, RTL837X_ACL_ACT_CTRL_REG(index), 0);
	if (ret)
		return ret;

	addr = index;
	ret = rtl837x_ita_execute(priv, RTL837X_TABLE_ACL_ACT,
				  RTL837X_TABLE_OPERA_WRITE, &addr, 0, 0,
				  raw, ARRAY_SIZE(raw));
	if (ret)
		return ret;

	ctrl = FIELD_PREP(RTL837X_ACL_ACT_CTRL_ENABLE_MASK, action->enable) |
	       FIELD_PREP(RTL837X_ACL_ACT_CTRL_NOT_MASK, action->invert);

	return regmap_write(priv->map, RTL837X_ACL_ACT_CTRL_REG(index), ctrl);
}

/**
 * rtl837x_acl_port_set_enable() - enable or disable ACL on a port
 * @priv: driver context
 * @port: port index
 * @enable: true to process ingress frames through ACL
 *
 * Return: 0 on success, , or a negative error code on register
 * access failure
 */
int rtl837x_acl_port_set_enable(struct realtek_priv *priv, u8 port,
				bool enable)
{
	return regmap_update_bits(priv->map, RTL837X_ACL_PORT_EN_REG,
				  BIT(port), enable ? BIT(port) : 0);
}

/**
 * rtl837x_acl_port_get_enable() - read the ACL enable state of a port
 * @priv: driver context
 * @port: port index
 * @enable: output ACL enable state
 *
 * Return: 0 on success, -EINVAL for an invalid argument, or a negative
 * error code on register access failure.
 */
int rtl837x_acl_port_get_enable(struct realtek_priv *priv, u8 port,
				bool *enable)
{
	u32 val;
	int ret;

	if (!enable)
		return -EINVAL;

	ret = regmap_read(priv->map, RTL837X_ACL_PORT_EN_REG, &val);
	if (ret)
		return ret;

	*enable = !!(val & BIT(port));

	return 0;
}

/**
 * rtl837x_acl_port_set_unmatch_permit() - set the unmatched-frame policy
 * @priv: driver context
 * @port: port index
 * @permit: true to permit frames that match no ACL rule, false to drop them
 *
 * Return: 0 on success, or -EINVAL for an invalid port.
 */
int rtl837x_acl_port_set_unmatch_permit(struct realtek_priv *priv, u8 port,
					bool permit)
{
	return regmap_update_bits(priv->map,
				  RTL837X_ACL_PORT_UNMATCH_PERMIT_REG,
				  BIT(port), permit ? BIT(port) : 0);
}

/**
 * rtl837x_acl_port_get_unmatch_permit() - read the unmatched-frame policy
 * @priv: driver context
 * @port: port index
 * @permit: output unmatched-frame policy
 *
 * Return: 0 on success, -EINVAL for an invalid argument, or a negative
 * error code on register access failure.
 */
int rtl837x_acl_port_get_unmatch_permit(struct realtek_priv *priv, u8 port,
					bool *permit)
{
	u32 val;
	int ret;

	if (!permit)
		return -EINVAL;

	ret = regmap_read(priv->map,
			  RTL837X_ACL_PORT_UNMATCH_PERMIT_REG, &val);
	if (ret)
		return ret;

	*permit = !!(val & BIT(port));

	return 0;
}

/**
 * rtl837x_acl_template_get() - read one of the ACL templates
 * @priv: driver context
 * @index: template index, 0..RTL837X_ACL_TEMPLATE_COUNT - 1
 * @tpl: output template
 *
 * Return: 0 on success, -EINVAL for an invalid argument, or a negative
 * error code on register access failure.
 */
int rtl837x_acl_template_get(struct realtek_priv *priv, u8 index,
			     struct rtl837x_acl_template *tpl)
{
	u32 reg;
	u32 val;
	int ret;

	if (index >= RTL837X_ACL_TEMPLATE_COUNT || !tpl)
		return -EINVAL;

	reg = RTL837X_ACL_TEMPLATE_CTRL_REG(index);

	ret = regmap_read(priv->map, reg + 4, &val);
	if (ret)
		return ret;
	rtl837x_acl_unpack_fields(val, &tpl->field[0]);

	ret = regmap_read(priv->map, reg, &val);
	if (ret)
		return ret;
	rtl837x_acl_unpack_fields(val, &tpl->field[4]);

	return 0;
}

/**
 * rtl837x_acl_template_set() - write one of the ACL templates
 * @priv: driver context
 * @index: template index, 0..RTL837X_ACL_TEMPLATE_COUNT - 1
 * @tpl: template to write
 *
 * Each of the eight fields must be a valid &enum rtl837x_acl_field_type.
 *
 * Return: 0 on success, -EINVAL for an invalid argument, or a negative
 * error code on register access failure.
 */
int rtl837x_acl_template_set(struct realtek_priv *priv, u8 index,
			     const struct rtl837x_acl_template *tpl)
{
	u32 reg;
	int ret;
	int i;

	if (index >= RTL837X_ACL_TEMPLATE_COUNT || !tpl)
		return -EINVAL;

	for (i = 0; i < RTL837X_ACL_TEMPLATE_FIELD_COUNT; i++) {
		if (!rtl837x_acl_field_type_valid(tpl->field[i]))
			return -EINVAL;
	}

	reg = RTL837X_ACL_TEMPLATE_CTRL_REG(index);

	ret = regmap_write(priv->map, reg + 4,
			   rtl837x_acl_pack_fields(&tpl->field[0]));
	if (ret)
		return ret;

	return regmap_write(priv->map, reg,
			    rtl837x_acl_pack_fields(&tpl->field[4]));
}

/**
 * rtl837x_acl_field_sel_get() - read a user-defined field selector
 * @priv: driver context
 * @index: field selector index, 0..RTL837X_ACL_FIELD_SEL_COUNT - 1
 * @format: output start-of-data format
 * @offset: output byte offset
 *
 * Return: 0 on success, -EINVAL for an invalid argument, or a negative
 * error code on register access failure.
 */
int rtl837x_acl_field_sel_get(struct realtek_priv *priv, u8 index,
			      enum rtl837x_acl_field_sel_format *format,
			      u8 *offset)
{
	u32 val;
	int ret;

	if (index >= RTL837X_ACL_FIELD_SEL_COUNT || !format || !offset)
		return -EINVAL;

	ret = regmap_read(priv->map, RTL837X_ACL_FIELD_SEL_REG(index), &val);
	if (ret)
		return ret;

	*format = (enum rtl837x_acl_field_sel_format)
		FIELD_GET(RTL837X_ACL_FIELD_SEL_FORMAT_MASK, val);
	*offset = (u8)FIELD_GET(RTL837X_ACL_FIELD_SEL_OFFSET_MASK, val);

	return 0;
}

/**
 * rtl837x_acl_field_sel_set() - configure a user-defined field selector
 * @priv: driver context
 * @index: field selector index, 0..RTL837X_ACL_FIELD_SEL_COUNT - 1
 * @format: start-of-data format
 * @offset: byte offset within the selected format
 *
 * Return: 0 on success, -EINVAL for an invalid argument, or a negative
 * error code on register access failure.
 */
int rtl837x_acl_field_sel_set(struct realtek_priv *priv, u8 index,
			      enum rtl837x_acl_field_sel_format format,
			      u8 offset)
{
	if (index >= RTL837X_ACL_FIELD_SEL_COUNT)
		return -EINVAL;

	return regmap_write(priv->map, RTL837X_ACL_FIELD_SEL_REG(index),
			    FIELD_PREP(RTL837X_ACL_FIELD_SEL_FORMAT_MASK,
				       format) |
			    FIELD_PREP(RTL837X_ACL_FIELD_SEL_OFFSET_MASK,
				       offset));
}

/**
 * rtl837x_acl_vid_range_get() - read a VID range check entry
 * @priv: driver context
 * @index: range index, 0..RTL837X_ACL_RANGE_COUNT - 1
 * @type: output VID range type
 * @upper_vid: output upper VID bound
 * @lower_vid: output lower VID bound
 *
 * Return: 0 on success, -EINVAL for an invalid argument, or a negative
 * error code on register access failure.
 */
int rtl837x_acl_vid_range_get(struct realtek_priv *priv, u8 index,
			      enum rtl837x_acl_vid_range_type *type,
			      u16 *upper_vid, u16 *lower_vid)
{
	u32 val;
	int ret;

	if (index >= RTL837X_ACL_RANGE_COUNT || !type || !upper_vid ||
	    !lower_vid)
		return -EINVAL;

	ret = regmap_read(priv->map, RTL837X_ACL_VID_RANGE_REG(index), &val);
	if (ret)
		return ret;

	*type = (enum rtl837x_acl_vid_range_type)
		FIELD_GET(RTL837X_ACL_VID_RANGE_TYPE_MASK, val);
	*upper_vid = FIELD_GET(RTL837X_ACL_VID_RANGE_UPPER_MASK, val);
	*lower_vid = FIELD_GET(RTL837X_ACL_VID_RANGE_LOWER_MASK, val);

	return 0;
}

/**
 * rtl837x_acl_vid_range_set() - write a VID range check entry
 * @priv: driver context
 * @index: range index, 0..RTL837X_ACL_RANGE_COUNT - 1
 * @type: VID range type
 * @upper_vid: upper VID bound
 * @lower_vid: lower VID bound
 *
 * @lower_vid must not be greater than @upper_vid, and @upper_vid must fit
 * the 12-bit VID field.
 *
 * Return: 0 on success, -EINVAL for an invalid argument, or a negative
 * error code on register access failure.
 */
int rtl837x_acl_vid_range_set(struct realtek_priv *priv, u8 index,
			      enum rtl837x_acl_vid_range_type type,
			      u16 upper_vid, u16 lower_vid)
{
	if (index >= RTL837X_ACL_RANGE_COUNT)
		return -EINVAL;
	if (upper_vid > 0xfff || lower_vid > upper_vid)
		return -EINVAL;

	return regmap_write(priv->map, RTL837X_ACL_VID_RANGE_REG(index),
			    FIELD_PREP(RTL837X_ACL_VID_RANGE_TYPE_MASK,
				       type) |
			    FIELD_PREP(RTL837X_ACL_VID_RANGE_LOWER_MASK,
				       lower_vid) |
			    FIELD_PREP(RTL837X_ACL_VID_RANGE_UPPER_MASK,
				       upper_vid));
}

/**
 * rtl837x_acl_ip_range_get() - read an IP range check entry
 * @priv: driver context
 * @index: range index, 0..RTL837X_ACL_RANGE_COUNT - 1
 * @type: output IP range type
 * @upper_ip: output upper IP bound
 * @lower_ip: output lower IP bound
 *
 * Return: 0 on success, -EINVAL for an invalid argument, or a negative
 * error code on register access failure.
 */
int rtl837x_acl_ip_range_get(struct realtek_priv *priv, u8 index,
			     enum rtl837x_acl_ip_range_type *type,
			     u32 *upper_ip, u32 *lower_ip)
{
	u32 val;
	int ret;

	if (index >= RTL837X_ACL_RANGE_COUNT || !type || !upper_ip ||
	    !lower_ip)
		return -EINVAL;

	ret = regmap_read(priv->map, RTL837X_ACL_IP_RANGE_REG(index), &val);
	if (ret)
		return ret;
	*type = (enum rtl837x_acl_ip_range_type)
		FIELD_GET(RTL837X_ACL_IP_RANGE_TYPE_MASK, val);

	ret = regmap_read(priv->map, RTL837X_ACL_IP_RANGE_UPPER_REG(index),
			  upper_ip);
	if (ret)
		return ret;

	return regmap_read(priv->map, RTL837X_ACL_IP_RANGE_LOWER_REG(index),
			   lower_ip);
}

/**
 * rtl837x_acl_ip_range_set() - write an IP range check entry
 * @priv: driver context
 * @index: range index, 0..RTL837X_ACL_RANGE_COUNT - 1
 * @type: IP range type
 * @upper_ip: upper IP bound
 * @lower_ip: lower IP bound
 *
 * @lower_ip must not be greater than @upper_ip.
 *
 * Return: 0 on success, -EINVAL for an invalid argument, or a negative
 * error code on register access failure.
 */
int rtl837x_acl_ip_range_set(struct realtek_priv *priv, u8 index,
			     enum rtl837x_acl_ip_range_type type,
			     u32 upper_ip, u32 lower_ip)
{
	int ret;

	if (index >= RTL837X_ACL_RANGE_COUNT)
		return -EINVAL;
	if (lower_ip > upper_ip)
		return -EINVAL;

	ret = regmap_write(priv->map, RTL837X_ACL_IP_RANGE_REG(index),
			   FIELD_PREP(RTL837X_ACL_IP_RANGE_TYPE_MASK, type));
	if (ret)
		return ret;

	ret = regmap_write(priv->map, RTL837X_ACL_IP_RANGE_UPPER_REG(index),
			   upper_ip);
	if (ret)
		return ret;

	return regmap_write(priv->map, RTL837X_ACL_IP_RANGE_LOWER_REG(index),
			    lower_ip);
}

/**
 * rtl837x_acl_port_range_get() - read an L4 port range check entry
 * @priv: driver context
 * @index: range index, 0..RTL837X_ACL_RANGE_COUNT - 1
 * @type: output port range type
 * @upper_port: output upper port bound
 * @lower_port: output lower port bound
 *
 * Return: 0 on success, -EINVAL for an invalid argument, or a negative
 * error code on register access failure.
 */
int rtl837x_acl_port_range_get(struct realtek_priv *priv, u8 index,
			       enum rtl837x_acl_port_range_type *type,
			       u16 *upper_port, u16 *lower_port)
{
	u32 val;
	int ret;

	if (index >= RTL837X_ACL_RANGE_COUNT || !type || !upper_port ||
	    !lower_port)
		return -EINVAL;

	ret = regmap_read(priv->map, RTL837X_ACL_PORT_RANGE_REG(index), &val);
	if (ret)
		return ret;
	*type = (enum rtl837x_acl_port_range_type)
		FIELD_GET(RTL837X_ACL_PORT_RANGE_TYPE_MASK, val);

	ret = regmap_read(priv->map,
			  RTL837X_ACL_PORT_RANGE_BOUNDS_REG(index), &val);
	if (ret)
		return ret;

	*upper_port = FIELD_GET(RTL837X_ACL_PORT_RANGE_UPPER_MASK, val);
	*lower_port = FIELD_GET(RTL837X_ACL_PORT_RANGE_LOWER_MASK, val);

	return 0;
}

/**
 * rtl837x_acl_port_range_set() - write an L4 port range check entry
 * @priv: driver context
 * @index: range index, 0..RTL837X_ACL_RANGE_COUNT - 1
 * @type: port range type
 * @upper_port: upper port bound
 * @lower_port: lower port bound
 *
 * @lower_port must not be greater than @upper_port.
 *
 * Return: 0 on success, -EINVAL for an invalid argument, or a negative
 * error code on register access failure.
 */
int rtl837x_acl_port_range_set(struct realtek_priv *priv, u8 index,
			       enum rtl837x_acl_port_range_type type,
			       u16 upper_port, u16 lower_port)
{
	int ret;

	if (index >= RTL837X_ACL_RANGE_COUNT)
		return -EINVAL;
	if (lower_port > upper_port)
		return -EINVAL;

	ret = regmap_write(priv->map, RTL837X_ACL_PORT_RANGE_REG(index),
			   FIELD_PREP(RTL837X_ACL_PORT_RANGE_TYPE_MASK, type));
	if (ret)
		return ret;

	return regmap_write(priv->map,
			    RTL837X_ACL_PORT_RANGE_BOUNDS_REG(index),
			    FIELD_PREP(RTL837X_ACL_PORT_RANGE_LOWER_MASK,
				       lower_port) |
			    FIELD_PREP(RTL837X_ACL_PORT_RANGE_UPPER_MASK,
				       upper_port));
}
