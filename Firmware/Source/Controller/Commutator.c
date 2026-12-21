// -----------------------------------------
// Commutation logic
// ----------------------------------------

// Header
#include "Commutator.h"
//
#include "ZcRegistersDriver.h"
#include "DeviceObjectDictionary.h"
#include "CommutationTable.h"
#include "Global.h"
#include "DataTable.h"
#include "Delay.h"
#include "Constraints.h"

// Variables
//
CommutationState COMM_State = COMM_Def;

// Forward declarations
//
static void COMM_DischargeBeforeIcesOrIrrm();
bool COMM_ValidateIGBT(Int16U Position, ModuleTypes Module);
bool COMM_ValidateDiode(Int16U Position, ModuleTypes Module);

// Functions
//

Int32U COMM_CalcModuleType()
{
	return ((Int32U)DataTable[REG_DUT_CASE] * 100 + (Int32U)DataTable[REG_DUT_SCHEME]);
}
// ----------------------------------------

static void COMM_DischargeBeforeIcesOrIrrm()
{
	const Int16U DischargeMs = 10;

	COMM_SwitchToPE();
	DELAY_MS(DischargeMs);
}
// ----------------------------------------

void COMM_SwitchToPE()
{
	ZcRD_RegisterReset();
	COMM_State = COMM_Def;
}
// ----------------------------------------

bool COMM_ValidateRequest(Int16U ActionID, Int16U Position)
{
	ModuleTypes ModuleType = (ModuleTypes)COMM_CalcModuleType();

	if(Position != DUT_POS1 && Position != DUT_POS2)
		return false;

	switch(ActionID)
	{
		case ACT_COMM_PE:
		case ACT_COMM_NO_PE:
			return true;  // допустимо без проверки корпуса

		case ACT_COMM_VCESAT:
			return COMM_ValidateIGBT(Position, ModuleType);

		case ACT_COMM_VF:
		case ACT_COMM_ICES_OR_IRRM:
			if(ModuleType == MIRA_HB && Position == DUT_POS2)
				return false;
			return COMM_ValidateIGBT(Position, ModuleType) || COMM_ValidateDiode(Position, ModuleType);

		default:
			return false;
	}
}
// ----------------------------------------

bool COMM_ValidateIGBT(Int16U Position, ModuleTypes Module)
{
	if(Position == DUT_POS1)
	{
		switch(Module)
		{
			case MIAA_CE:
			case MIA2_CE:
			case MIAA_HB:
			case MIA2_HB:
			case MIF2_HB:
			case MIH2_HB:
			case MID2_HB:
			case MIA2_LC:
			case MIF2_LC:
			case MIH2_LC:
			case MIAA_LC:
			case MIDA_HB:
			case MIFA_HB:
			case MIFA_LC:
			case MIHA_HB:
			case MIHA_LC:
			case MIHM_SS:
			case MIHV_SS:
			case MISM_CH:
			case MISM_DS:
			case MISM_SS:
			case MISV_SS:
			case MIXM_HB:
			case MIXM_LR_LRD:
			case MIXV_HB:
			case CERT_MIXM_HB:
			case CERT_MIHM_SS:
			case MIRA_HB:
				return true;
			default:
				return false;
		}
	}
	else if(Position == DUT_POS2)
	{
		switch(Module)
		{
			case MIAA_CE:
			case MIA2_CE:
			case MIAA_HB:
			case MIA2_HB:
			case MIF2_HB:
			case MIH2_HB:
			case MID2_HB:
			case MIA2_HC:
			case MIF2_HC:
			case MIH2_HC:
			case MIAA_HC:
			case MIDA_HB:
			case MIFA_HB:
			case MIFA_HC:
			case MIHA_HB:
			case MIHA_HC:
			case MISM_DS:
			case MIXM_HB:
			case MIXV_HB:
			case CERT_MIXM_HB:
			case MIRA_HB:
				return true;
			default:
				return false;
		}
	}
	return false;
}
// ----------------------------------------

bool COMM_ValidateDiode(Int16U Position, ModuleTypes Module)
{
	if(Position == DUT_POS1)
	{
		switch(Module)
		{
			case MDAA_DD:
			case MDDA_DD:
			case MDFA_DD:
			case MDSM_SD:
			case MDSV_SD:
			case MIA2_HC:
			case MIF2_HC:
			case MIH2_HC:
			case MDA2_DD:
			case MDD2_DD:
			case MDF2_DD:
			case MIAA_HC:
			case MIFA_HC:
			case MDFA_SD:
			case MDF2_SD:
			case MIHA_HC:
				return true;
			default:
				return false;
		}
	}
	else if(Position == DUT_POS2)
	{
		switch(Module)
		{
			case MIA2_LC:
			case MIF2_LC:
			case MIH2_LC:
			case MDA2_DD:
			case MDD2_DD:
			case MDF2_DD:
			case MDAA_DD:
			case MDDA_DD:
			case MDFA_DD:
			case MDSM_SD:
			case MDSV_SD:
			case MIAA_LC:
			case MIFA_LC:
			case MIHA_LC:
			case MISM_CH:
			case MIXM_LR_LRD:
				return true;
			default:
				return false;
		}
	}
	return false;
}
// ----------------------------------------

void COMM_Commutate(Int16U ActionID)
{
	Int16U DUTPosition = DataTable[REG_DUT_POSITION];
	ModuleTypes Module = (ModuleTypes)COMM_CalcModuleType();

	if(COMM_State == COMM_IcesOrIrrm && ActionID != ACT_COMM_ICES_OR_IRRM)
		COMM_DischargeBeforeIcesOrIrrm();

	FPledForcedLight = true;

	switch(ActionID)
	{
		case ACT_COMM_PE:
		default:
			COMM_SwitchToPE();
			break;

		case ACT_COMM_NO_PE:
			COMM_State = COMM_NoPE;
			ZcRD_Commutate_macro(CT_DISCON_PE);
			break;

		case ACT_COMM_ICES_OR_IRRM:
		case ACT_COMM_VF:
			COMM_State = (ActionID == ACT_COMM_ICES_OR_IRRM) ? COMM_IcesOrIrrm : COMM_Uf;
			if(DUTPosition == DUT_POS1)
			{
				switch(Module)
				{
					case MDFA_SD:
					case MDF2_SD:
						if(ActionID == ACT_COMM_ICES_OR_IRRM)
							ZcRD_Commutate_macro(CT_ICES_POS1_GROUP_BLUE);
						else if(ActionID == ACT_COMM_VF)
							ZcRD_Commutate_macro(CT_UFW_POS1_GROUP_BLUE);
						break;
					case MIAA_CE:
					case MIA2_CE:
					case MIA2_HB:
					case MIF2_HB:
					case MIA2_HC:
					case MIF2_HC:
					case MIH2_HC:
					case MIH2_HB:
					case MID2_HB:
					case MIA2_LC:
					case MIF2_LC:
					case MIH2_LC:
					case MDA2_DD:
					case MDD2_DD:
					case MDF2_DD:
					case MIAA_HB:
					case MIAA_LC:
					case MIDA_HB:
					case MIFA_HB:
					case MIFA_LC:
					case MIHA_HB:
					case MIHA_LC:
					case MIHM_SS:
					case MIHV_SS:
					case MISM_CH:
					case MISM_DS:
					case MISM_SS:
					case MISV_SS:
					case MIXM_HB:
					case MIXM_LR_LRD:
					case MIXV_HB:
					case MDAA_DD:
					case MDDA_DD:
					case MDFA_DD:
					case MDSM_SD:
					case MDSV_SD:
					case MIAA_HC:
					case MIFA_HC:
					case MIHA_HC:
					case CERT_MIHM_SS:
					case CERT_MIXM_HB:
					case MIRA_HB:
						if(ActionID == ACT_COMM_ICES_OR_IRRM)
							ZcRD_Commutate_macro(CT_ICES_POS1_GROUP_GREEN);
						else if(ActionID == ACT_COMM_VF)
							ZcRD_Commutate_macro(CT_UFW_POS1_GROUP_GREEN);
						break;
					default:
						break;
				}
			}
			else if(DUTPosition == DUT_POS2)
			{
				switch(Module)
				{
					case MIAA_CE:
					case MIA2_CE:
						if(ActionID == ACT_COMM_ICES_OR_IRRM)
							ZcRD_Commutate_macro(CT_ICES_POS2_GROUP_ORANGE);
						else if(ActionID == ACT_COMM_VF)
							ZcRD_Commutate_macro(CT_UFW_POS2_GROUP_ORANGE);
						break;
					case MDSM_SD:
					case MDSV_SD:
					case MIXM_LR_LRD:
						if(ActionID == ACT_COMM_ICES_OR_IRRM)
							ZcRD_Commutate_macro(CT_ICES_POS2_GROUP_PURPLE);
						else if(ActionID == ACT_COMM_VF)
							ZcRD_Commutate_macro(CT_UFW_POS2_GROUP_PURPLE);
						break;
					case MIA2_HB:
					case MIF2_HB:
					case MIH2_HB:
					case MID2_HB:
					case MIA2_HC:
					case MIF2_HC:
					case MIH2_HC:
					case MIA2_LC:
					case MIF2_LC:
					case MIH2_LC:
					case MDA2_DD:
					case MDD2_DD:
					case MDF2_DD:
					case MIAA_HB:
					case MIAA_HC:
					case MIDA_HB:
					case MIFA_HB:
					case MIFA_HC:
					case MIHA_HB:
					case MIHA_HC:
					case MISM_DS:
					case MIXM_HB:
					case MIXV_HB:
					case MDAA_DD:
					case MDDA_DD:
					case MDFA_DD:
					case MIAA_LC:
					case MIFA_LC:
					case MIHA_LC:
					case MISM_CH:
					case CERT_MIXM_HB:
						if(ActionID == ACT_COMM_ICES_OR_IRRM)
							ZcRD_Commutate_macro(CT_ICES_POS2_GROUP_BLUE);
						else if(ActionID == ACT_COMM_VF)
							ZcRD_Commutate_macro(CT_UFW_POS2_GROUP_BLUE);
						break;
					default:
						break;
				}
			}
			break;

		case ACT_COMM_VCESAT:
			COMM_State = COMM_Ucesat;
			if(DUTPosition == DUT_POS1)
			{
				switch(Module)
				{
					case MIAA_CE:
					case MIA2_CE:
					case MIA2_HB:
					case MIF2_HB:
					case MIH2_HB:
					case MID2_HB:
					case MIA2_LC:
					case MIF2_LC:
					case MIH2_LC:
					case MIAA_HB:
					case MIAA_LC:
					case MIDA_HB:
					case MIFA_HB:
					case MIFA_LC:
					case MIHA_HB:
					case MIHA_LC:
					case MIHM_SS:
					case MIHV_SS:
					case MISM_CH:
					case MISM_DS:
					case MISM_SS:
					case MISV_SS:
					case MIXM_HB:
					case MIXM_LR_LRD:
					case MIXV_HB:
					case CERT_MIHM_SS:
					case CERT_MIXM_HB:
					case MIRA_HB:
						ZcRD_Commutate_macro(CT_UCESAT_POS1_GROUP_GREEN);
						break;
					default:
						break;
				}
			}
			else if(DUTPosition == DUT_POS2)
			{
				switch(Module)
				{
					case MIAA_CE:
					case MIA2_CE:
						ZcRD_Commutate_macro(CT_UCESAT_POS2_GROUP_ORANGE);
						break;
					case MIA2_HB:
					case MIF2_HB:
					case MIH2_HB:
					case MIA2_HC:
					case MIF2_HC:
					case MIH2_HC:
					case MID2_HB:
					case MIAA_HB:
					case MIAA_HC:
					case MIDA_HB:
					case MIFA_HB:
					case MIFA_HC:
					case MIHA_HB:
					case MIHA_HC:
					case MISM_DS:
					case MIXM_HB:
					case MIXV_HB:
					case CERT_MIXM_HB:
					case MIRA_HB:
						ZcRD_Commutate_macro(CT_UCESAT_POS2_GROUP_BLUE);
						break;
					default:
						break;
				}
			}
			break;
		case ACT_PMXU_COMM_DIAG_COUPLE_L:
			ZcRD_Commutate_macro(CT_DIAG_COUPLE_L);
			break;
		case ACT_PMXU_COMM_DIAG_COUPLE_C:
			ZcRD_Commutate_macro(CT_DIAG_COUPLE_C);
			break;
		case ACT_PMXU_COMM_DIAG_COUPLE_H:
			ZcRD_Commutate_macro(CT_DIAG_COUPLE_H);
			break;
	}

	FPledForcedLight = false;
}
// ----------------------------------------
