// ========================================================================
// Base class for an un-systematically shifted (i.e. CV) universe.
// Implement "Get" functions for all the quantities that you need for your
// analysis.
//
// This class inherits from PU::sUniverse. PU::DCVU may already define
// your "Get" functions the way you want them. In that case, you  don't need to
// re-write them here.
// ========================================================================
#ifndef CVUNIVERSE_cxx
#define CVUNIVERSE_cxx


#include <map>
#include <string>
#include <vector>
#include <algorithm>

#include "include/CVUniverse.h"
#include "CVUniverse.h"

using namespace PlotUtils;

namespace {

double MeVGeV = 0.001;  // lazy conversion from MeV to GeV before filling histos
bool m_useNeutronCVReweight = true;

}  // namespace

//==============================================================================
// Calorimetry spline setup
//==============================================================================
// Path to MParamFiles calibration file
std::string splines_file = "$MPARAMFILESROOT/data/Calibrations/energy_calib/CalorimetryTunings.txt";

// Initialize calorimetric correction for tracker
util::CaloCorrection Nu_tracker(splines_file.c_str(), "NukeCC_Nu_Tracker");
util::CaloCorrection AntiNu_tracker(splines_file.c_str(), "NukeCC_AntiNu_Tracker");
// arguments:
// 1. path to calibration file
// 2. name of the calorimetric spline

// ===========================================================
// ====================== Configurables ======================
// ===========================================================

///////////////// Defaults and Declarations /////////////////
// Analysis var
int CVUniverse::m_analysis_neutrino_pdg = -14;
// double CVUniverse::m_min_blob_zvtx = 4750.0;
double CVUniverse::m_min_blob_zvtx = 5980.0;
double CVUniverse::m_photon_energy_cut = 10.0;                             // in MeV
double CVUniverse::m_proton_ke_cut = NSFDefaults::TrueProtonKECutCentral;  // Default value
int CVUniverse::m_maxNCands_neutron = 9999;                                // Default of 2, set in params file with NeutronConfig
// recoil variable
NuConfig CVUniverse::m_recoil_branch_config = Json::Value::null;
std::string CVUniverse::m_recoil_branch = "recoil_energy_nonmuon_nonvtx0mm";

// neutron stuff
NuConfig CVUniverse::m_neutron_config = Json::Value::null;
// std::unique_ptr<NeutronMultiplicity::NeutEvent> m_neutevent(new NeutronMultiplicity::NeutEvent());  // default vals

NuConfig CVUniverse::m_proton_score_config = Json::Value::null;
std::vector<double> CVUniverse::m_proton_score_Q2QEs = {0.2, 0.6};
std::vector<double> CVUniverse::m_proton_score_mins = {0.2, 0.1, 0.0};
// std::vector<double> CVUniverse::m_proton_score_Q2QEs = {0.2, 0.6};
// std::vector<double> CVUniverse::m_proton_score_mins = {0.4, 0.3, 0.2};
/*
The vectors
        m_proton_score_Q2QEs
        m_proton_score_mins
come from m_proton_score_config through SetProtonScoreConfig().

Substituting
        q2qe   = m_proton_score_Q2QEs
        pscore = m_proton_score_mins
these vectors are interpreted to mean...
         ____________________________________________________________
        |                             |                             |
        |  for...                     |  proton if...               |
        |_____________________________|_____________________________|
        |                             |                             |
        |            Q2QE <= q2qe[0]  |  proton score >= pscore[0]  |
        |  q2qe[0] < Q2QE <= q2qe[1]  |  proton score >= pscore[1]  |
        |  q2qe[1] < Q2QE             |  proton score >= pscore[2]  |
        |_____________________________|_____________________________|

Valid proton score configuration inputs are of the form:

        "ProtonScoreConfig": {
                "band1":{ "Q2QE_max":0.2, "pass_proton_score_min":0.2 },
                "band2":{ "Q2QE_range":[0.2,0.6], "pass_proton_score_min":0.1 },
                "band3":{ "Q2QE_min":0.6, "pass_proton_score_min":0.0 }
        },

        which means
         ______________________________________________
        |                     |                       |
        |  for...             |  proton if...         |
        |_____________________|_______________________|
        |                     |                       |
        |        Q2QE <= 0.2  |  proton score >= 0.2  | 
        |  0.2 < Q2QE <= 0.6  |  proton score >= 0.1  |
        |  0.6 < Q2QE         |  proton score >= 0.0  |
        |_____________________|_______________________|

        In terms of q2qe and pscore this would be:

        "ProtonScoreConfig": {
                "band1":{ "Q2QE_max":q2qe[0], "pass_proton_score_min":pscore[0] },
                "band2":{ "Q2QE_range":[q2qe[0],q2qe[1]], "pass_proton_score_min":pscore[1] },
                "band3":{ "Q2QE_min":q2qe[1], "pass_proton_score_min":pscore[2] }
        },

-OR-

        "ProtonScoreConfig": { "pass_proton_score_min":0.15 },

        which means for
         ________________________________________________
        |                      |                        |
        |  for...              |  proton if...          |
        |______________________|________________________|
        |                      |                        |
        |  all values of Q2QE  |  proton score >= 0.15  |
        |______________________|________________________|

        In terms of q2qe and pscore this would be:

        "ProtonScoreConfig": { "pass_proton_score_min":pscore[0] },

*/

// Don't need these if I turn off data for MC only variables
// bool CVUniverse::isMC() const {
//     //std::cout << "check" << m_chw->IsValid("wgt") << std::endl;
//     return m_chw->IsValid("wgt");
// }

// bool CVUniverse::isValid(const std::string & a) const {
//     //std::cout << "check" << m_chw->IsValid("wgt") << std::endl;
//     return m_chw->IsValid(a);
// }

bool CVUniverse::_is_analysis_neutrino_pdg_set = false;
bool CVUniverse::_is_min_blob_zvtx_set = false;
bool CVUniverse::_is_photon_energy_cut_set = false;
bool CVUniverse::_is_proton_ke_cut_set = false;
bool CVUniverse::_is_proton_score_config_set = false;
bool CVUniverse::_is_recoil_branch_set = false;
bool CVUniverse::_is_neutron_config_set = false;
// bool CVUniverse::_is_neut_event_set = false;

///////////////// Incoming Neutrino PDG /////////////////
int CVUniverse::GetAnalysisNeutrinoPDG() { return m_analysis_neutrino_pdg; }
bool CVUniverse::SetAnalysisNeutrinoPDG(int neutrino_pdg, bool print) {
    if (_is_analysis_neutrino_pdg_set) {
        std::cout << "WARNING: YOU ATTEMPTED TO SET PHOTON ENERGY CUT A SECOND TIME. "
                  << "THIS IS NOT ALLOWED FOR CONSISTENCY." << std::endl;
        return 0;
    } else {
        m_analysis_neutrino_pdg = neutrino_pdg;
        _is_analysis_neutrino_pdg_set = true;
        if (print) std::cout << "Analysis neutrino PDG set to " << m_analysis_neutrino_pdg << std::endl;
        return 1;
    }
}

///////////////// Neutron Blob Config /////////////////
// TOOD
// int CVUniverse::GetNeutronConfig(bool print = false) {
//     if (!_is_neutron_config_set) {  // Uses default configuration, which produces default m_proton_score_* values
//         std::cout << "\nWARNING: USING DEFAULT NEUTRON CONFIGURATION.\n\n";
//         // TODO: set up default here like in proton score? Maybe just build into the neutcand file
//         // m_proton_score_config.ReadFromString(R"({"band1":{"Q2QE_max":0.2,"pass_proton_score_min":0.2},"band2":{"Q2QE_range":[0.2,0.6],"pass_proton_score_min":0.1},"band3":{"Q2QE_min":0.6,"pass_proton_score_min":0.0}})");
//         if (print) m_neutron_config.Print();
//     } else {
//         if (print) {
//             std::cout << "\nUsing neutron score configuration provided by user configuration file.\n\n";
//             m_neutron_config.Print();
//         }
//     }
//     return m_neutron_config;
// }

// bool CVUniverse::SetNeutronConfig(NuConfig neutronConfig, bool print=false) {
//     if (_is_neutron_config_set) {
//         std::cout << "WARNING: YOU ATTEMPTED TO SET NEUTRON CONFIGURATION A SECOND TIME. "
//                   << "THIS IS NOT ALLOWED FOR CONSISTENCY." << std::endl;
//         return 0;
//     } else {
//         // TODO set all the values now here?
//         m_neutron_config = neutronConfig;
//         if (print) m_neutron_config.Print();
//         _is_neutron_config_set = true;
//         return 1;
//     }
// }

// Legacy blob z min config vvv
///////////////// Blob minimum Z vertex in order to be counted /////////////////
double CVUniverse::GetMinBlobZVtx() { return m_min_blob_zvtx; }
bool CVUniverse::SetMinBlobZVtx(double min_zvtx, bool print) {
    if (_is_min_blob_zvtx_set) {
        std::cout << "WARNING: YOU ATTEMPTED TO SET MIN BLOB ZVTX A SECOND TIME. "
                  << "THIS IS NOT ALLOWED FOR CONSISTENCY." << std::endl;
        return 0;
    } else {
        m_min_blob_zvtx = min_zvtx;
        _is_min_blob_zvtx_set = true;
        if (print) std::cout << "Minimum blob Z vertex cutoff set to " << m_min_blob_zvtx << std::endl;
        return 1;
    }
}

///////////////// Photon Energy Cut /////////////////
double CVUniverse::GetPhotonEnergyCut() { return m_photon_energy_cut; }
bool CVUniverse::SetPhotonEnergyCut(double energy, bool print) {
    if (_is_photon_energy_cut_set) {
        std::cout << "WARNING: YOU ATTEMPTED TO SET PHOTON ENERGY CUT A SECOND TIME. "
                  << "THIS IS NOT ALLOWED FOR CONSISTENCY." << std::endl;
        return 0;
    } else {
        m_photon_energy_cut = energy;
        _is_photon_energy_cut_set = true;
        if (print) std::cout << "Photon low energy cutoff set to " << m_photon_energy_cut << " MeV" << std::endl;
        return 1;
    }
}

///////////////// Proton KE Cut setting /////////////////
double CVUniverse::GetProtonKECut() { return m_proton_ke_cut; }
bool CVUniverse::SetProtonKECut(double proton_KECut, bool print) {
    if (_is_proton_ke_cut_set) {
        std::cout << "WARNING: YOU ATTEMPTED TO SET PROTON KE CUT A SECOND TIME. "
                  << "THIS IS NOT ALLOWED FOR CONSISTENCY." << std::endl;
        return 0;
    } else {
        m_proton_ke_cut = proton_KECut;
        _is_proton_ke_cut_set = true;
        if (print) std::cout << "ProtonKECut set to " << m_proton_ke_cut << " MeV" << std::endl;
        return 1;
    }
}

///////////////// Proton Score configuration /////////////////
NuConfig CVUniverse::GetProtonScoreConfig(bool print = false) {
    if (!_is_proton_score_config_set) {  // Uses default configuration, which produces default m_proton_score_* values
        std::cout << "\nUSING DEFAULT PROTON SCORE CONFIGURATION.\n\n";
        m_proton_score_config.ReadFromString(R"({"band1":{"Q2QE_max":0.2,"pass_proton_score_min":0.2},"band2":{"Q2QE_range":[0.2,0.6],"pass_proton_score_min":0.1},"band3":{"Q2QE_min":0.6,"pass_proton_score_min":0.0}})");
        if (print) m_proton_score_config.Print();
    } else {
        std::cout << "\nUsing proton score configuration provided by user configuration file.\n\n";
        if (print) m_proton_score_config.Print();
    }
    return m_proton_score_config;
}

bool CVUniverse::SetProtonScoreConfig(NuConfig protonScoreConfig, bool print) {
    if (_is_proton_score_config_set) {
        std::cout << "WARNING: YOU ATTEMPTED TO SET PROTON SCORE CONFIGURATION A SECOND TIME. "
                  << "THIS IS NOT ALLOWED FOR CONSISTENCY." << std::endl;
        return 0;
    } else {
        m_proton_score_config = protonScoreConfig;
        if (print) m_proton_score_config.Print();
        if (m_proton_score_config.GetKeys().size() == 1) {
            // Passing proton score value same for all values of Q2QE
            m_proton_score_mins = {};
            m_proton_score_Q2QEs = {};
            m_proton_score_mins.push_back(m_proton_score_config.GetDouble("pass_proton_score_min"));
        } else {  // There are Q2QE values that dictate passing proton score values
            m_proton_score_mins = {};
            m_proton_score_Q2QEs = {};
            for (auto band : m_proton_score_config.GetKeys()) {
                NuConfig bandConfig = m_proton_score_config.GetConfig(band);
                m_proton_score_mins.push_back(bandConfig.GetDouble("pass_proton_score_min"));
                if (bandConfig.IsMember("Q2QE_max")) {
                    m_proton_score_Q2QEs.push_back(bandConfig.GetDouble("Q2QE_max"));
                } else if (bandConfig.IsMember("Q2QE_range")) {
                    m_proton_score_Q2QEs.push_back(bandConfig.GetDoubleVector("Q2QE_range")[1]);
                }
            }
        }
        _is_proton_score_config_set = true;
        return 1;
    }
}

NuConfig CVUniverse::GetNeutronConfig(bool print) {
    if (!_is_neutron_config_set) {  // Uses default configuration, which produces default m_proton_score_* values
        std::cout << "\nUSING DEFAULT Neutron CONFIGURATION.\n\n";
        m_neutron_config = NuConfig();
        if (print) m_neutron_config.Print();
        // m_proton_score_config.ReadFromString(R"({"band1":{"Q2QE_max":0.2,"pass_proton_score_min":0.2},"band2":{"Q2QE_range":[0.2,0.6],"pass_proton_score_min":0.1},"band3":{"Q2QE_min":0.6,"pass_proton_score_min":0.0}})");
        // if (print) m_proton_score_config.Print();
    } else {
        std::cout << "\nUsing neutron configuration provided by user configuration file.\n\n";
        if (print) m_neutron_config.Print();
    }
    return m_neutron_config;
}

bool CVUniverse::SetNeutronConfig(NuConfig neutron_config, bool print) {
    if (_is_neutron_config_set) {
        std::cout << "WARNING: YOU ATTEMPTED TO SET NEUTRON CONFIGURATION A SECOND TIME. "
                  << "THIS IS NOT ALLOWED FOR CONSISTENCY." << std::endl;
        return 0;
    } else {
        std::cout << "\nUsing neutron configuration provided by user configuration file.\n"; //\n\n";
        _is_neutron_config_set = true;
        m_neutron_config = neutron_config;
        if (print) m_neutron_config.Print();
        if (m_neutron_config.IsMember("maxNCands")) {
            m_maxNCands_neutron = m_neutron_config.GetInt("maxNCands");
            std::cout << " \tSet max number of neutron blob candidates for removal (m_maxNCands_neutron) to " << m_maxNCands_neutron << "\n\n";
        } else {
            std::cout << " \tMax number of neutron blob candidates for removal. Defaulting (m_maxNCands_neutron) to" << m_maxNCands_neutron << "\n\n";
        }
        // m_neutevent = std::make_unique<NeutronMultiplicity::NeutEvent>(NeutronMultiplicity::NeutEvent(m_neutron_config));
    }
    return 1;
}

void CVUniverse::SetNeutEvent(bool dotruth) {
    // if (CVUniverse::m_neutron_config->IsMember("doneutron")){
    //     if (CVUniverse::m_neutron_config->GetBool("doneutron"))
    //         return;
    // }
    // std::cout << "_is neut_event_set ";
    if (_is_neut_event_set) {
        // std::cout << "true" << std::endl;
        this->m_neutevent->Reset();
    } else {
        // std::cout << "false" << std::endl;

        // m_neutevent = new NeutronMultiplicity::NeutEvent(CVUniverse::m_neutron_config);
        this->m_neutevent = std::make_shared<NeutronMultiplicity::NeutEvent>(CVUniverse::m_neutron_config);
        _is_neut_event_set = true;
    }
    if (!m_neutevent->GetDoNeutron())
        return;
    ROOT::Math::XYZVector pmu(GetMuon4V().X(), GetMuon4V().Y(), GetMuon4V().Z());
    ROOT::Math::XYZVector vtx(GetVec<double>("vtx").at(0), GetVec<double>("vtx").at(1), GetVec<double>("vtx").at(2));
    std::vector<ROOT::Math::XYZVector> blobbegpositions = GetBlobsBegPos();
    // std::vector<ROOT::Math::XYZVector> blobendpositions = GetBlobsEndPos();
    this->m_neutevent->SetCands(CVUniverse::GetNMADBlobs(),
                                vtx,
                                pmu,
                                CVUniverse::GetPrimaryProtonTrackEnd());

    this->m_neutevent->SetReco(GetVec<int>((GetAnaToolName() + "_BlobID").c_str()),
                               GetVec<int>((GetAnaToolName() + "_BlobIs3D").c_str()),
                               GetVec<int>((GetAnaToolName() + "_Blob2DView").c_str()),
                            //    GetVec<int>((GetAnaToolName() + "_BlobNClusters").c_str()),
                            //    GetVec<int>((GetAnaToolName() + "_BlobNHeavyIonizingClusters").c_str()),
                               GetVec<double>((GetAnaToolName() + "_BlobTotalE").c_str()),
                            //    GetVec<double>((GetAnaToolName() + "_BlobClusterMaxE").c_str()),
                               blobbegpositions//, 
                            //    blobendpositions
                            );
    if (dotruth) {
        // if (CVUniverse::GetNMADBlobs() != 0) std::cout << "truth set " << CVUniverse::GetNMADBlobs() << std::endl;
        this->m_neutevent->SetTruth(GetVec<int>((GetAnaToolName() + "_BlobMCPID").c_str()),
                                    GetVec<int>((GetAnaToolName() + "_BlobTopMCPID").c_str()));//,
                                    // GetVec<double>((GetAnaToolName() + "_BlobMCTopTrackPx").c_str()),
                                    // GetVec<double>((GetAnaToolName() + "_BlobMCTopTrackPy").c_str()),
                                    // GetVec<double>((GetAnaToolName() + "_BlobMCTopTrackPz").c_str()));
    }

}

void CVUniverse::ResetNeutEvent() {
    if (_is_neut_event_set) {
        this->m_neutevent->Reset();
        // _is_neut_event_set = false;
    }
}

// ========================================================================
// ============================== Get Weight ==============================
// ========================================================================

double CVUniverse::GetWeight() const {
    double wgt_flux_and_cv = 1., wgt_genie = 1., wgt_2p2h = 1.;
    double wgt_rpa = 1., wgt_mueff = 1.;
    double wgt_geant = 1.0;
    // flux + cv
    wgt_flux_and_cv = GetFluxAndCVWeight();

    // genie
    wgt_genie = GetGenieWeight();

    // 2p2h
    wgt_2p2h = GetLowRecoil2p2hWeight();

    // rpa
    wgt_rpa = GetRPAWeight();

    if (!IsTruth()) wgt_geant = GetGeantHadronWeight();
    // if(wgt_geant != 1.0) std::cout << ShortName() << wgt_geant << std::endl;

    // MINOS muon tracking efficiency
    if (!IsTruth() && IsMinosMatchMuon()) wgt_mueff = GetMinosEfficiencyWeight();

    return wgt_flux_and_cv * wgt_genie * wgt_2p2h * wgt_rpa * wgt_mueff * wgt_geant;
}

double CVUniverse::GetCoherentPiWeight() const {
    if (GetInt("mc_intType") != 4) return 1.0;
    if (GetInt("mc_intType") == 4) {
        int nFSpi = GetInt("mc_nFSPart");
        double epi = -1.0;
        double angle = -9999.;
        double mass = 139.569;
        for (int i = 0; i < nFSpi; i++) {
            int pdg = GetVecElem("mc_FSPartPDG", i);
            if (pdg != abs(211)) continue;
            double epi = GetVecElem("mc_FSPartE", i)/1000.;
            TVector3 p3pi(GetVecElem("mc_FSPartPx", i), GetVecElem("mc_FSPartPy", i), GetVecElem("mc_FSPartPz", i));
            p3pi.RotateX(MinervaUnits::numi_beam_angle_rad);
            angle = abs(p3pi.Theta())*180./M_PI;  //*180./M_PI;
            break;
        }
        if (epi < 0)
            return 1.0;
        else if (angle < 0)
            return 1.0;
        else {
            return GetCoherentPiWeight(angle,epi);
        }
    } else
        return 1.0;
}

double CVUniverse::GetDiffractiveWeight() const {
    if (GetInt("mc_intType") != 4)
        return 1.;
    if (!IsInPlastic() && !PlotUtils::TargetUtils::Get().InWaterTargetMC(GetVecElem("mc_vtx", 0),
                                                                         GetVecElem("mc_vtx", 1),
                                                                         GetVecElem("mc_vtx", 2), GetInt("mc_targetZ")))
        return 1.;
    else
        return 1.4368;
}

bool CVUniverse::IsInPlastic() const {
    if (!IsInHexagon(GetVecElem("mc_vtx", 0), GetVecElem("mc_vtx", 1), 1000.0))
        return false;  // This is in the calorimeters

    double mc_vtx_z = GetVecElem("mc_vtx", 2);
    if (mc_vtx_z > 8467.0) return false;  // Ditto

    int mc_nuclei = GetInt("mc_targetZ");
    // In the carbon target?  The z is gotten from NukeBinningUtils
    if (fabs(mc_vtx_z - 4945.92) <=
            PlotUtils::TargetProp::ThicknessMC::Tgt3::C / 2 &&
        mc_nuclei == 6)
        return false;

    // In the water target?
    if (5200 < mc_vtx_z && mc_vtx_z < 5420 && (mc_nuclei == 8 || mc_nuclei == 1))
        return false;

    // Finally, do you have target material?  I'm going to say lead/iron isn't a
    // big consideration elsewhere in the detector
    if (mc_nuclei == 26 || mc_nuclei == 82) return false;

    return true;
}

bool CVUniverse::IsInHexagon(double x, double y, double apothem) const {
    double lenOfSide = apothem * (2 / sqrt(3));
    double slope = (lenOfSide / 2.0) / apothem;
    double xp = fabs(x);
    double yp = fabs(y);

    if ((xp * xp + yp * yp) < apothem * apothem)
        return true;
    else if (xp <= apothem && yp * yp < lenOfSide / 2.0)
        return true;
    else if (xp <= apothem && yp < lenOfSide - xp * slope)
        return true;

    return false;
}
// ========================================================================
// Write a "Get" function for all quantities access by your analysis.
// For composite quantities (e.g. Enu) use a calculator function.
//
// Currently PlotUtils::MinervaUniverse may already define some functions
// that you want. The future of these functions is uncertain. You might want
// to write all your own functions for now.
// ========================================================================

// fast filter that reproduces CCQENu tuple cuts

bool CVUniverse::FastFilter() const {
    bool result = false;
    // if (GetMultiplicity() < 1) return result;
    // if (GetIsMinosMatchTrack() != -1) return result; // this is bad
    // if (GetZVertex() < 5980 || GetZVertex() > 8422) return result;
    // if (GetApothemX() > 850.) return result;
    // if (GetApothemY() > 850.) return result;
    if (GetZVertex() < 5800. || GetZVertex() > 8500.) return result;
    if (GetApothemX() > 900.) return result;
    if (GetApothemY() > 900.) return result;
    return true;
}
bool CVUniverse::TrueFastFilter() const { return true; }

double CVUniverse::GetEventID() const { return GetDouble("eventID"); }
int CVUniverse::GetMultiplicity() const { return GetInt("multiplicity"); }
int CVUniverse::GetDeadTime() const { return GetInt("phys_n_dead_discr_pair_upstream_prim_track_proj"); }

// ----------------------- Analysis-related Variables ------------------------

int CVUniverse::GetIsMinosMatchTrack() const {
    return GetInt("isMinosMatchTrack");
    // return GetInt("muon_is_minos_match_track"); 
}

double CVUniverse::GetEnuHadGeV() const { return CVUniverse::GetEmuGeV() + CVUniverse::GetHadronEGeV(); }  // GetEnuGeV()?
double CVUniverse::GetTrueEnuGeV() const { return GetDouble("mc_incomingE") * MeVGeV; }

double CVUniverse::GetEnuCCQEGeV() const {
    int charge = GetAnalysisNuPDG() > 0 ? 1 : -1;
    // std::cout << " before try" << GetEmu() <<  std::endl;
    double val = PlotUtils::nuEnergyCCQE(GetEmu(), GetPmu(), GetThetamu(), charge);  // un-PlotUtil's this?
    // std::cout << " try to getEnuCCQE" << val << std::endl;
    return val * MeVGeV;
}  // both neutrino and antinu

double CVUniverse::GetTrueEnuDiffGeV() const {
   //
        return GetTrueEnuGeV() - GetTrueEnuCCQEGeV();
    //}
    return 0.;
}

double CVUniverse::GetTrueEnuRatio() const {
    //if (isMC()) {
        return GetTrueEnuCCQEGeV() / GetTrueEnuGeV();
    //}
    return 0.;
}

double CVUniverse::GetRecoTrueEnuRatio() const {
   // if (isMC()) {
        return GetEnuCCQEGeV() / GetTrueEnuGeV();
   // }
    return 0.;
}

double CVUniverse::GetTrueEnuCCQEGeV() const {
    int charge = GetAnalysisNuPDG() > 0 ? 1 : -1;
    // std::cout << " before try" << GetEmu() <<  std::endl;
    double val = PlotUtils::nuEnergyCCQE(GetElepTrue(), GetPlepTrue(), GetThetalepTrue(), charge);  // un-PlotUtil's this?
    // std::cout << " try to getEnuCCQE" << val << std::endl;
    return val * MeVGeV;
}  // may be a better way to implement this

double CVUniverse::GetQ2QEGeV() const {
    const double q2min = 0.001;
    int charge = GetAnalysisNuPDG() > 0 ? 1 : -1;
    if (CVUniverse::GetEnuCCQEGeV() <= 0.0) return 0.0;
    // std::cout<<"CVUniverse::GetQ2QE Cannot calculate neutrino energy "<<std::endl;
    else {
        // Q2 = 2.0*GetEnuCCQE() * ( GetEmu() - GetPmu() * cos( GetThetamu() ) ) - pow( MinervaUnits::M_mu, 2 );
        double q2 = PlotUtils::qSquaredCCQE(GetEmu(), GetPmu(), GetThetamu(), charge) * MeVGeV * MeVGeV;
        //  if(q2 < q2min)q2 =  q2min;
        return q2;
    }
    // return Q2;
}

double CVUniverse::GetTrueQ2QEGeV() const {
    const double q2min = 0.001;
    int charge = GetAnalysisNuPDG() > 0 ? 1 : -1;
    double q2 = PlotUtils::qSquaredCCQE(GetElepTrue(), GetPlepTrue(), GetThetalepTrue(), charge) * MeVGeV * MeVGeV;
    // if(q2 < q2min)q2 =  q2min;
    return q2;
}

double CVUniverse::GetQ0QEGeV() const {
    const double q2min = 0.001;
    // int charge = GetAnalysisNuPDG() > 0? 1:-1;
    if (CVUniverse::GetEnuCCQEGeV() <= 0.0) return 0.0;
    // std::cout<<"CVUniverse::GetQ2QE Cannot calculate neutrino energy "<<std::endl;
    else {
        double q0 = GetEnuCCQEGeV() - GetEmuGeV();

        return q0;
    }
    // return Q2;
}

// This nucleon is not at rest so invert x = Q2/2Mnu with x=1;
double CVUniverse::GetTrueQ0QEGeV() const {
    // double q0 =  GetTrueEnuCCQEGeV()-GetTrueEmuGeV();
    static double over_ptimes2 = 1 / (2 * .93827);
    double q0 = GetTrueQ2GeV() * over_ptimes2;
    return q0;
}

double CVUniverse::GetTrueQ0GeV() const {
    double q0 = GetTrueEnuGeV() - GetTrueEmuGeV();
    return q0;
}

double CVUniverse::GetLog10Q2QEGeV() const { return std::log10(CVUniverse::GetQ2QEGeV()); }
double CVUniverse::GetTrueLog10Q2QEGeV() const { return std::log10(GetTrueQ2QEGeV()); }

// ------------------------------ Muon Variables -----------------------------

double CVUniverse::GetEmuGeV() const { return std::sqrt(GetPmu() * GetPmu() + pow(MinervaUnits::M_mu, 2)) * MeVGeV; }
double CVUniverse::GetTrueEmuGeV() const { return GetElepTrue() * MeVGeV; }  // not sure if this is right
double CVUniverse::GetPmuGeV() const { return GetPmu() * MeVGeV; }
double CVUniverse::GetTruePmuGeV() const { return GetPlepTrue() * MeVGeV; }
double CVUniverse::GetPparMuGeV() const { return GetPmuGeV() * std::cos(GetThetamu()); }
double CVUniverse::GetTruePparMuGeV() const { return GetTruePmuGeV() * std::cos(GetTrueThetamu()); }
double CVUniverse::GetPperpMuGeV() const { return GetPmuGeV() * std::sin(GetThetamu()); }
double CVUniverse::GetTruePperpMuGeV() const { return GetTruePmuGeV() * std::sin(GetTrueThetamu()); }

double CVUniverse::GetTrueThetaXmu() const {
    TVector3 p3lep(GetVecElem("mc_primFSLepton", 0), GetVecElem("mc_primFSLepton", 1), GetVecElem("mc_primFSLepton", 2));
    p3lep.RotateX(MinervaUnits::numi_beam_angle_rad);
    double px = p3lep[0];
    double pz = p3lep[2];
    // std::cout << "tx " << px << " " << pz << std::endl;
    return std::atan2(px, pz);
}
double CVUniverse::GetTrueThetaYmu() const {
    TVector3 p3lep(GetVecElem("mc_primFSLepton", 0), GetVecElem("mc_primFSLepton", 1), GetVecElem("mc_primFSLepton", 2));
    p3lep.RotateX(MinervaUnits::numi_beam_angle_rad);
    double py = p3lep[1];
    double pz = p3lep[2];
    // std::cout << "tx " << px << " " << pz << std::endl;
    return std::atan2(py, pz);
}
double CVUniverse::GetTrueThetamu() const {
    TVector3 p3lep(GetVecElem("mc_primFSLepton", 0), GetVecElem("mc_primFSLepton", 1), GetVecElem("mc_primFSLepton", 2));
    p3lep.RotateX(MinervaUnits::numi_beam_angle_rad);
    return p3lep.Theta();  // HMS fix this after a question from Christian
}
// double CVUniverse::GetTrueThetamu() const { return GetThetalepTrue(); }

double CVUniverse::GetThetamuDegrees() const { return GetThetamu() * 180 / M_PI; }
double CVUniverse::GetTrueThetamuDegrees() const { return GetTrueThetamu() * 180 / M_PI; }

double CVUniverse::GetCosThetamu() const { return std::cos(GetThetamu());}
double CVUniverse::GetTrueCosThetamu() const { return std::cos(GetTrueThetamu()); }

double CVUniverse::GetThetaXmuDegrees() const { return GetThetaXmu() * 180 / M_PI; }
double CVUniverse::GetTrueThetaXmuDegrees() const { return GetTrueThetaXmu() * 180 / M_PI; }
double CVUniverse::GetThetaYmuDegrees() const { return GetThetaYmu() * 180 / M_PI; }
double CVUniverse::GetTrueThetaYmuDegrees() const { return GetTrueThetaYmu() * 180 / M_PI; }

// ----------------------------- Proton Variables ----------------------------

double CVUniverse::GetHadronEGeV() const { return (GetCalRecoilEnergyGeV() + GetNonCalRecoilEnergyGeV()); }

int CVUniverse::GetNumberOfProtonCandidates() const {
    int count = 0;
    if (GetPrimaryProtonScore1() >= 0) count++;
    count += GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores1_sz").c_str());
    return count;
}

// double CVUniverse::GetProtonScore(int i) const {
//     if (i == 0)
//         return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_score").c_str());
//     else if (GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores_sz").c_str()) < i)
//         return -1.;
//     else
//         return GetVecElem(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores").c_str(), i - 1);
// }

double CVUniverse::GetProtonScore1(int i) const {
    if (i == 0)
        return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_score1").c_str());
    else if (GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores1_sz").c_str()) < i)
        return -1.;
    else
        return GetVecElem(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores1").c_str(), i - 1);
}
double CVUniverse::GetProtonScore_0() const { return GetProtonScore(0); }
double CVUniverse::GetProtonScore_1() const { return GetProtonScore(1); }
double CVUniverse::GetProtonScore_2() const { return GetProtonScore(2); }
double CVUniverse::GetProtonScore_3() const { return GetProtonScore(3); }
double CVUniverse::GetProtonScore_4() const { return GetProtonScore(4); }
double CVUniverse::GetProtonScore_5() const { return GetProtonScore(5); }
double CVUniverse::GetProtonScore_6() const { return GetProtonScore(6); }
double CVUniverse::GetProtonScore_7() const { return GetProtonScore(7); }
double CVUniverse::GetProtonScore_8() const { return GetProtonScore(8); }
double CVUniverse::GetProtonScore_9() const { return GetProtonScore(9); }

// int CVUniverse::GetPassProtonScoreCut(double score, double tree_Q2) const {
//     if (score < 0) return -1;
//     // These values based off fit to proton scores of protons and pions, targetting bins with 50% each
//     if (tree_Q2 < 0.025) {
//         if (score > 0.3428) return 1;
//         else return 0;
//     }
//     if (tree_Q2 > 0.8) {
//         if (score > 0.1383) return 1;
//         else return 0;
//     } 
//     double passingscore = -0.059*log(tree_Q2) + 0.1251;
//     if (score > passingscore) return 1;
//     return 0;
//     // int index = 0;
//     // for (int i = 0; i < m_proton_score_Q2QEs.size(); i++) {
//     //     if (tree_Q2 >= m_proton_score_Q2QEs[i]) index++;
//     // }
//     // if (score < m_proton_score_mins[index])
//     //     return 0;
//     // else
//     //     return 1;
// }

int CVUniverse::GetPassProtonScoreCut(double score, double tree_Q2) const {
    // This one is designed to work with protonscore1
    // This is prioritizing 80% purity of tracks as protons
    // if (score < 0) return -1;
    // if (tree_Q2 < 0.025) {
    //     if (score > 0.28)
    //         return 1;
    //     else
    //         return 0;
    // }
    // if (tree_Q2 > 0.4) {
    //     if (score > 0.12)
    //         return 1;
    //     else
    //         return 0;
    // }
    // double passingscore = -0.058 * log(tree_Q2) + 0.671;
    // if (score > passingscore) return 1;
    // return 0;

    // // This one priortizes 80% efficiency to get proton tracks
    // if (score < 0) return -1;
    // if (tree_Q2 < 0.4) {
    //     if (score > 0.18)
    //         return 1;
    //     else
    //         return 0;
    // }
    // if (tree_Q2 > 1.6) {
    //     if (score > 0.08)
    //         return 1;
    //     else
    //         return 0;
    // }
    // double passingscore = -0.072 * log(tree_Q2) + 0.1172;
    // if (score > passingscore) return 1;
    // return 0;

    // This is a hybrid approach, favoring low q2 acceptance esp
    if (score < 0) return -1;
    if (tree_Q2 < 0.1) {
        if (score > 0.18)
            return 1;
        else
            return 0;
    }
    if (tree_Q2 > 1.6) {
        if (score > 0.06)
            return 1;
        else
            return 0;
    }
    double passingscore = -0.043 * log(tree_Q2) + 0.0843;
    if (score > passingscore) return 1;
    return 0;
    // return GetPassProtonScoreCut(GetProtonScore_1(), GetQ2QEGeV());
}

int CVUniverse::GetPassScoreCutProton_0() const { return GetPassProtonScoreCut(GetProtonScore_0(), GetQ2QEGeV()); }
int CVUniverse::GetPassScoreCutProton_1() const { return GetPassProtonScoreCut(GetProtonScore_1(), GetQ2QEGeV()); }
int CVUniverse::GetPassScoreCutProton_2() const { return GetPassProtonScoreCut(GetProtonScore_2(), GetQ2QEGeV()); }
int CVUniverse::GetPassScoreCutProton_3() const { return GetPassProtonScoreCut(GetProtonScore_3(), GetQ2QEGeV()); }
int CVUniverse::GetPassScoreCutProton_4() const { return GetPassProtonScoreCut(GetProtonScore_4(), GetQ2QEGeV()); }
int CVUniverse::GetPassScoreCutProton_5() const { return GetPassProtonScoreCut(GetProtonScore_5(), GetQ2QEGeV()); }
int CVUniverse::GetPassScoreCutProton_6() const { return GetPassProtonScoreCut(GetProtonScore_6(), GetQ2QEGeV()); }
int CVUniverse::GetPassScoreCutProton_7() const { return GetPassProtonScoreCut(GetProtonScore_7(), GetQ2QEGeV()); }
int CVUniverse::GetPassScoreCutProton_8() const { return GetPassProtonScoreCut(GetProtonScore_8(), GetQ2QEGeV()); }
int CVUniverse::GetPassScoreCutProton_9() const { return GetPassProtonScoreCut(GetProtonScore_9(), GetQ2QEGeV()); }

int CVUniverse::GetSecondaryProtonCandidateCount1() const {
    return GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores1_sz").c_str());
}

int CVUniverse::GetSecondaryProtonCandidateCount() const {
    return GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores_sz").c_str());
}

int CVUniverse::GetPassAllProtonScoreCuts(std::vector<double> scores, double tree_Q2) const {
    for (auto score : scores) {
        if (GetPassProtonScoreCut(score, tree_Q2) == 0) return 0;
    }
    return 1;
    // int index = 0;
    // for (int i = 0; i < m_proton_score_Q2QEs.size(); i++) {
    //     if (tree_Q2 >= m_proton_score_Q2QEs[i]) index++;
    // }
    // for (auto score : scores) {
    //     if (score < m_proton_score_mins[index]) return 0;
    // }
    // return 1;
}

double CVUniverse::GetPrimaryProtonScore() const {
    return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_score").c_str());
}
double CVUniverse::GetPrimaryProtonScore1() const {
    return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_score1").c_str());
}
double CVUniverse::GetPrimaryProtonScore2() const {
    return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_score2").c_str());
}

int CVUniverse::GetIsAllTracksProtons() const {
    // This assumes you have a multiplicity cut set up to have 2 or more
    double tree_Q2 = GetQ2QEGeV();
    double proton_score = GetPrimaryProtonScore();
    int prim_pass = GetPassProtonScoreCut(proton_score, tree_Q2);
    if (prim_pass == 0)
        return prim_pass; // If primary doesn't pass, don't really care about secondary

    int n_sec_proton_scores = GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores_sz").c_str());
    if (n_sec_proton_scores == 0) 
        return prim_pass;  // If no secondary candidates, just return primary

    std::vector<double> sec_proton_scores = GetVecDouble(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores").c_str());
    int sec_pass = GetPassAllProtonScoreCuts(sec_proton_scores, tree_Q2);

    return sec_pass; // Since we got primaries checked to get here, just need to return value for secondaries here
}

// int CVUniverse::GetIsPrimaryProton() const {
//     if (GetMultiplicity() < 2) return 1;  // NA when multiplicity is < 2
//     // define and get applicable variables
//     double tree_Q2 = GetQ2QEGeV();
//     double proton_score = GetPrimaryProtonScore();
//     int passes = GetPassProtonScoreCut(proton_score, tree_Q2);
//     return passes;
// }
int CVUniverse::GetIsPrimaryProton() const {
    if (GetMultiplicity() < 2) return 1;  // NA when multiplicity is < 2
    // define and get applicable variables
    double tree_Q2 = GetQ2QEGeV();
    double proton_score1 = GetPrimaryProtonScore1();
    int passes = GetPassProtonScoreCut(proton_score1, tree_Q2);
    return passes;
}

// Proton Candidate End-of-Track Clusters
int CVUniverse::GetAreClustsFoundAtPrimaryProtonEnd() const {
    if (GetInt("clusters_found_at_end_proton_prong_sz") > 0) {
        return GetVecElem("clusters_found_at_end_proton_prong", 0);
    } else
        return -1;
}
int CVUniverse::GetNumClustsProtonEnd(int i) const {
    if (GetInt("number_clusters_at_end_proton_prong_sz") > i) {
        return GetVecElem("number_clusters_at_end_proton_prong", i);
    } else
        return -1;
}
int CVUniverse::GetNumClustsPrimaryProtonEnd() const { return GetNumClustsProtonEnd(0); }
int CVUniverse::GetNumClustsSecProtonEnd_1() const { return GetNumClustsProtonEnd(1); }
int CVUniverse::GetNumClustsSecProtonEnd_2() const { return GetNumClustsProtonEnd(2); }
int CVUniverse::GetNumClustsSecProtonEnd_3() const { return GetNumClustsProtonEnd(3); }
int CVUniverse::GetNumClustsSecProtonEnd_4() const { return GetNumClustsProtonEnd(4); }
int CVUniverse::GetNumClustsSecProtonEnd_5() const { return GetNumClustsProtonEnd(5); }
int CVUniverse::GetNumClustsSecProtonEnd_6() const { return GetNumClustsProtonEnd(6); }

// Calibrated Energy in cluster(s) at end of proton candidate track
double CVUniverse::GetCalibEClustsProtonEnd(int i) const {
    if (GetInt("calibE_clusters_at_end_proton_prong_sz") > i) {
        return GetVecElem("calibE_clusters_at_end_proton_prong", i);
    } else if (GetNumClustsProtonEnd(i) >= 0)
        return 0.;
    else
        return -1.;
}
double CVUniverse::GetCalibEClustsPrimaryProtonEnd() const { return GetCalibEClustsProtonEnd(0); }
double CVUniverse::GetCalibEClustsSecProtonEnd_1() const { return GetCalibEClustsProtonEnd(1); }
double CVUniverse::GetCalibEClustsSecProtonEnd_2() const { return GetCalibEClustsProtonEnd(2); }
double CVUniverse::GetCalibEClustsSecProtonEnd_3() const { return GetCalibEClustsProtonEnd(3); }
double CVUniverse::GetCalibEClustsSecProtonEnd_4() const { return GetCalibEClustsProtonEnd(4); }
double CVUniverse::GetCalibEClustsSecProtonEnd_5() const { return GetCalibEClustsProtonEnd(5); }
double CVUniverse::GetCalibEClustsSecProtonEnd_6() const { return GetCalibEClustsProtonEnd(6); }

// Visible Energy in cluster(s) at end of proton candidate track
double CVUniverse::GetVisEClustsProtonEnd(int i) const {
    if (GetInt("visE_clusters_at_end_proton_prong_sz") > i) {
        return GetVecElem("visE_clusters_at_end_proton_prong", i);
    } else if (GetNumClustsProtonEnd(i) >= 0)
        return 0.;
    else
        return -1.;
}
double CVUniverse::GetVisEClustsPrimaryProtonEnd() const { return GetVisEClustsProtonEnd(0); }
double CVUniverse::GetVisEClustsSecProtonEnd_1() const { return GetVisEClustsProtonEnd(1); }
double CVUniverse::GetVisEClustsSecProtonEnd_2() const { return GetVisEClustsProtonEnd(2); }
double CVUniverse::GetVisEClustsSecProtonEnd_3() const { return GetVisEClustsProtonEnd(3); }
double CVUniverse::GetVisEClustsSecProtonEnd_4() const { return GetVisEClustsProtonEnd(4); }
double CVUniverse::GetVisEClustsSecProtonEnd_5() const { return GetVisEClustsProtonEnd(5); }
double CVUniverse::GetVisEClustsSecProtonEnd_6() const { return GetVisEClustsProtonEnd(6); }

// Proton Candidate Track Misc
double CVUniverse::GetPrimaryProtonTrackLength() const { return GetDouble("proton_track_length"); }
double CVUniverse::GetPrimaryProtonTrackEndX() const { return GetDouble("proton_track_endx"); }
double CVUniverse::GetPrimaryProtonTrackEndY() const { return GetDouble("proton_track_endy"); }
double CVUniverse::GetPrimaryProtonTrackEndZ() const { return GetDouble("proton_track_endz"); }
// double CVUniverse::GetPrimaryProtonTrackEndX() const { return GetDouble((GetAnaToolName() + "_proton_endPointX").c_str()); }
// double CVUniverse::GetPrimaryProtonTrackEndY() const { return GetDouble((GetAnaToolName() + "_proton_endPointY").c_str()); }
// double CVUniverse::GetPrimaryProtonTrackEndZ() const { return GetDouble((GetAnaToolName() + "_proton_endPointZ").c_str()); }

ROOT::Math::XYZVector CVUniverse::GetPrimaryProtonTrackEnd() const {
    return ROOT::Math::XYZVector(CVUniverse::GetPrimaryProtonTrackEndX(), CVUniverse::GetPrimaryProtonTrackEndY(), CVUniverse::GetPrimaryProtonTrackEndZ());
}

// Proton candidate angles wrt beam
double CVUniverse::GetProtonAngle(int i) const {
    if (i == 0) {
        return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_theta").c_str());
    } else if (GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_theta_fromdEdx_sz").c_str()) >= i) {
        return GetVecElem(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_theta_fromdEdx").c_str(), i - 1);
    } else
        return -9999.;
}

double CVUniverse::GetPrimaryProtonAngle() const { return GetProtonAngle(0); }
double CVUniverse::GetSecProtonAngle_1() const { return GetProtonAngle(1); }
double CVUniverse::GetSecProtonAngle_2() const { return GetProtonAngle(2); }
double CVUniverse::GetSecProtonAngle_3() const { return GetProtonAngle(3); }
double CVUniverse::GetSecProtonAngle_4() const { return GetProtonAngle(4); }
double CVUniverse::GetSecProtonAngle_5() const { return GetProtonAngle(5); }
double CVUniverse::GetSecProtonAngle_6() const { return GetProtonAngle(6); }

double CVUniverse::GetProtonPhi(int i) const {
    if (i == 0) {
        return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_phi").c_str());
    } else if (GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_phi_sz").c_str()) >= i) { //Only works on CCQENu
        return GetVecElem(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_phi").c_str(), i - 1);
    } else
        return -9999.;
}

double CVUniverse::GetPrimaryProtonPhi() const { return GetProtonPhi(0); }
// double CVUniverse::GetSecProtonPhi_1() const { return GetProtonPhi(1); }
// double CVUniverse::GetSecProtonPhi_2() const { return GetProtonPhi(2); }
// double CVUniverse::GetSecProtonPhi_3() const { return GetProtonPhi(3); }
// double CVUniverse::GetSecProtonPhi_4() const { return GetProtonPhi(4); }
// double CVUniverse::GetSecProtonPhi_5() const { return GetProtonPhi(5); }
// double CVUniverse::GetSecProtonPhi_6() const { return GetProtonPhi(6); }

double CVUniverse::GetProtonP(int i) const {
    if (i == 0) {
        return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_P_fromdEdx").c_str());
    } else if (GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_P_fromdEdx_sz").c_str()) >= i) {
        return GetVecElem(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_P_fromdEdx").c_str(), i - 1);
    } else
        return -9999.;
}

double CVUniverse::GetProtonPx(int i) const {
    if (i == 0) {
        return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_Px_fromdEdx").c_str());
    } else if (GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_Px_fromdEdx_sz").c_str()) >= i) {
        return GetVecElem(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_Px_fromdEdx").c_str(), i - 1);
    } else
        return -9999.;
}

double CVUniverse::GetProtonPy(int i) const {
    if (i == 0) {
        return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_Py_fromdEdx").c_str());
    } else if (GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_Py_fromdEdx_sz").c_str()) >= i) {
        return GetVecElem(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_Py_fromdEdx").c_str(), i - 1);
    } else
        return -9999.;
}

double CVUniverse::GetProtonPz(int i) const {
    if (i == 0) {
        return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_Pz_fromdEdx").c_str());
    } else if (GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_Pz_fromdEdx_sz").c_str()) >= i) {
        return GetVecElem(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_Pz_fromdEdx").c_str(), i - 1);
    } else
        return -9999.;
}
// Gap between interaction vertex and start of proton candidate track (mm)
double CVUniverse::GetProtonTrackVtxGap(int i) const {
    double startX;
    double startY;
    double startZ;
    if (i == 0) {
        startX = GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_startPointX").c_str());
        startY = GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_startPointY").c_str());
        startZ = GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_startPointZ").c_str());
        if (startZ < 0) return -1.;
    } else {
        startX = GetVecElem(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_startPointX").c_str(), i - 1);
        startY = GetVecElem(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_startPointY").c_str(), i - 1);
        startZ = GetVecElem(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_startPointZ").c_str(), i - 1);
        if (startZ < 0) return -1.;
    }
    std::vector<double> vtx = GetVec<double>("vtx");

    double gap = sqrt(pow(startX - vtx[0], 2) + pow(startY - vtx[1], 2) + pow(startZ - vtx[2], 2));
    return gap;
}
double CVUniverse::GetPrimaryProtonTrackVtxGap() const { return GetProtonTrackVtxGap(0); }
double CVUniverse::GetSecProtonTrackVtxGap_1() const { return GetProtonTrackVtxGap(1); }
double CVUniverse::GetSecProtonTrackVtxGap_2() const { return GetProtonTrackVtxGap(2); }
double CVUniverse::GetSecProtonTrackVtxGap_3() const { return GetProtonTrackVtxGap(3); }
double CVUniverse::GetSecProtonTrackVtxGap_4() const { return GetProtonTrackVtxGap(4); }
double CVUniverse::GetSecProtonTrackVtxGap_5() const { return GetProtonTrackVtxGap(5); }
double CVUniverse::GetSecProtonTrackVtxGap_6() const { return GetProtonTrackVtxGap(6); }

// Proton candidate T from dEdx of candidate track
double CVUniverse::GetProtonTfromdEdx(int index) const {
    if (index == 0) return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_T_fromdEdx").c_str());
    return GetVecElem(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_T_fromdEdx").c_str(), index - 1);
}

double CVUniverse::GetProtonCalibE(int index) const {
    if (index == 0) return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_calib_energy").c_str());
    return GetVecElem(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_T_fromCalo").c_str(), index - 1);
}

double CVUniverse::GetPrimaryProtonTfromdEdx() const {
    return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_T_fromdEdx").c_str());
}
double CVUniverse::GetSecProtonTfromdEdx(int i) const {
    if (GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_T_fromdEdx_sz").c_str()) > i) {
        return GetVecElem(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_T_fromdEdx").c_str(), i);
    } else
        return -1.;
}
double CVUniverse::GetSecProtonTfromdEdx_1() const { return GetSecProtonTfromdEdx(0); }
double CVUniverse::GetSecProtonTfromdEdx_2() const { return GetSecProtonTfromdEdx(1); }
double CVUniverse::GetSecProtonTfromdEdx_3() const { return GetSecProtonTfromdEdx(2); }
double CVUniverse::GetSecProtonTfromdEdx_4() const { return GetSecProtonTfromdEdx(3); }
double CVUniverse::GetSecProtonTfromdEdx_5() const { return GetSecProtonTfromdEdx(4); }
double CVUniverse::GetSecProtonTfromdEdx_6() const { return GetSecProtonTfromdEdx(5); }

// Proton candidate total E from T in dEdX and calibrated E in clusters at end of track
double CVUniverse::GetTotalProtonEnergy(int i) const {
    double dEdxT;
    double clusterE = GetVecElem("calibE_clusters_at_end_proton_prong", i);
    int clusterE_sz = GetInt("calibE_clusters_at_end_proton_prong_sz");

    if (clusterE_sz <= i)
        clusterE = 0;
    else

        if (i == 0)
        dEdxT = GetPrimaryProtonTfromdEdx();
    else
        dEdxT = GetSecProtonTfromdEdx(i);

    return dEdxT + clusterE;
}
double CVUniverse::GetTotalPrimaryProtonEnergy() const { return GetTotalProtonEnergy(0); }
double CVUniverse::GetTotalSecProtonEnergy_1() const { return GetTotalProtonEnergy(1); }
double CVUniverse::GetTotalSecProtonEnergy_2() const { return GetTotalProtonEnergy(2); }
double CVUniverse::GetTotalSecProtonEnergy_3() const { return GetTotalProtonEnergy(3); }
double CVUniverse::GetTotalSecProtonEnergy_4() const { return GetTotalProtonEnergy(4); }
double CVUniverse::GetTotalSecProtonEnergy_5() const { return GetTotalProtonEnergy(5); }
double CVUniverse::GetTotalSecProtonEnergy_6() const { return GetTotalProtonEnergy(6); }

// Fraction of measured proton candidate energy in cone clusters
double CVUniverse::GetProtonFractionEnergyInCone(int i) const {
    double clusterE = GetCalibEClustsProtonEnd(i);
    double totalE = GetTotalProtonEnergy(i);
    if (clusterE < 0)
        return -1.;
    else
        return clusterE / totalE;
}
double CVUniverse::GetPrimaryProtonFractionEnergyInCone() const { return GetProtonFractionEnergyInCone(0); }
double CVUniverse::GetSecProtonFractionEnergyInCone_1() const { return GetProtonFractionEnergyInCone(1); }
double CVUniverse::GetSecProtonFractionEnergyInCone_2() const { return GetProtonFractionEnergyInCone(2); }
double CVUniverse::GetSecProtonFractionEnergyInCone_3() const { return GetProtonFractionEnergyInCone(3); }
double CVUniverse::GetSecProtonFractionEnergyInCone_4() const { return GetProtonFractionEnergyInCone(4); }
double CVUniverse::GetSecProtonFractionEnergyInCone_5() const { return GetProtonFractionEnergyInCone(5); }
double CVUniverse::GetSecProtonFractionEnergyInCone_6() const { return GetProtonFractionEnergyInCone(6); }

// Proton candidate true KE
double CVUniverse::GetProtonTrueKE(int i) const {
    if (i == 0 && GetInt("proton_prong_PDG") == 2212) {
        return GetVecElem("proton_prong_4p", 0) - MinervaUnits::M_p;
    } else if (GetInt("seco_protons_prong_4p_E_sz") >= i && GetProtonCandidatePDG(i) == 2212) {
        return GetVecElem("seco_protons_prong_4p_E", i - 1) - MinervaUnits::M_p;
    } else
        return -1.;
}
double CVUniverse::GetPrimaryProtonTrueKE() const { return GetProtonTrueKE(0); }
double CVUniverse::GetSecProtonTrueKE_1() const { return GetProtonTrueKE(1); }
double CVUniverse::GetSecProtonTrueKE_2() const { return GetProtonTrueKE(2); }
double CVUniverse::GetSecProtonTrueKE_3() const { return GetProtonTrueKE(3); }
double CVUniverse::GetSecProtonTrueKE_4() const { return GetProtonTrueKE(4); }
double CVUniverse::GetSecProtonTrueKE_5() const { return GetProtonTrueKE(5); }
double CVUniverse::GetSecProtonTrueKE_6() const { return GetProtonTrueKE(6); }

// Proton candidate PDG
int CVUniverse::GetProtonCandidatePDG(int i) const {
    if (i == 0) {
        return GetInt("proton_prong_PDG");
    } else if (GetInt("sec_protons_prong_PDG_sz") >= i) {
        return GetVecElem("sec_protons_prong_PDG", i - 1);
    } else
        return -1;
}
int CVUniverse::GetPrimaryProtonCandidatePDG() const { return GetProtonCandidatePDG(0); }
int CVUniverse::GetSecProtonCandidatePDG_1() const { return GetProtonCandidatePDG(1); }
int CVUniverse::GetSecProtonCandidatePDG_2() const { return GetProtonCandidatePDG(2); }
int CVUniverse::GetSecProtonCandidatePDG_3() const { return GetProtonCandidatePDG(3); }
int CVUniverse::GetSecProtonCandidatePDG_4() const { return GetProtonCandidatePDG(4); }
int CVUniverse::GetSecProtonCandidatePDG_5() const { return GetProtonCandidatePDG(5); }
int CVUniverse::GetSecProtonCandidatePDG_6() const { return GetProtonCandidatePDG(6); }

int CVUniverse::GetPlotProtonCandMCPID(int index) const {
    if (GetMultiplicity() < index + 2) {
        return -9999;
    }
    int pid = GetProtonCandidatePDG(index);
    if (pid == -1)
        return -9999;
    if (pid == 2112)  // neutron
        return 1;
    else if (pid == 2212)  // proton
        return 2;
    else if (pid == 111)  // pi0
        return 3;
    else if (pid == 211)  // pi+
        return 4;
    else if (pid == -211)  // pi-
        return 5;
    else if (pid == 22)  // photon
        return 6;
    else if (abs(pid) == 11)  // electron
        return 7;
    else if (abs(pid) == 13)  // muon
        return 8;
    else if (pid == 0)  // no genie parent
        return 9;
    else {
        // std::cout << "other pid = " << pid << std::endl;
        return 10;
    }
}

int CVUniverse::GetPlotPrimaryProtonCandMCPID() const {
    return CVUniverse::GetPlotProtonCandMCPID(0);
}

double CVUniverse::GetEnergyDiffTruedEdx() const {
    return GetPrimaryProtonTrueKE() - GetTotalPrimaryProtonEnergy();
}

int CVUniverse::GetRecoTruthIsPrimaryProton() const {
    if (GetInt("proton_prong_PDG") == 2212)
        return 1;
    else
        return 0;
}
int CVUniverse::GetRecoTruthIsPrimaryPion() const {
    int pdg = GetInt("proton_prong_PDG");
    if (pdg == 211 || pdg == -211)
        return 1;
    else
        return 0;
}
int CVUniverse::GetRecoTruthIsPrimaryOther() const {
    int pdg = GetInt("proton_prong_PDG");
    if (pdg == 2212 || pdg == 211 || pdg == -211)
        return 0;
    else
        return 1;
}

int CVUniverse::GetTruthHasSingleProton() const { return GetInt("truth_reco_has_single_proton"); }

int CVUniverse::GetAllExtraTracksProtons() const {
    if (GetMultiplicity() < 2) return 1;  // NA when multiplicity is < 2
    int n_sec_proton_scores = GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores_sz").c_str());
    if (n_sec_proton_scores == 0) return 1;  // NA if not secondary proton candidates

    // define and get applicable variables
    double tree_Q2 = GetQ2QEGeV();
    std::vector<double> sec_proton_scores = GetVecDouble(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores").c_str());

    int passes = GetPassAllProtonScoreCuts(sec_proton_scores, tree_Q2);
    return passes;
}

int CVUniverse::GetAllExtraTracksProtons1() const {
    if (GetMultiplicity() < 2) return 1;  // NA when multiplicity is < 2
    int n_sec_proton_scores1 = GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores1_sz").c_str());
    if (n_sec_proton_scores1 == 0) return 1;  // NA if not secondary proton candidates

    // define and get applicable variables
    double tree_Q2 = GetQ2QEGeV();
    std::vector<double> sec_proton_scores1 = GetVecDouble(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores1").c_str());

    int passes = GetPassAllProtonScoreCuts(sec_proton_scores1, tree_Q2);
    return passes;
}

int CVUniverse::GetProtonCount() const {
    if (GetMultiplicity() < 2) return 0;
    int count = 0;
    double tree_Q2 = GetQ2QEGeV();
    double proton_score = GetPrimaryProtonScore();
    if (GetPassProtonScoreCut(proton_score, tree_Q2)) count++;
    int n_sec_proton_scores = GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores_sz").c_str());
    std::vector<double> sec_proton_scores = GetVecDouble(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores").c_str());
    for (int i = 0; i < n_sec_proton_scores; i++) {
        if (GetPassProtonScoreCut(sec_proton_scores[i], tree_Q2)) count++;
    }
    return count;
}
int CVUniverse::GetProtonCount1() const {
    if (GetMultiplicity() < 2) return 0;
    int count = 0;
    double tree_Q2 = GetQ2QEGeV();
    double proton_score1 = GetPrimaryProtonScore1();
    if (GetPassProtonScoreCut(proton_score1, tree_Q2)) count++;
    int n_sec_proton_scores1 = GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores1_sz").c_str());
    std::vector<double> sec_proton_scores1 = GetVecDouble(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores1").c_str());
    for (int i = 0; i < n_sec_proton_scores1; i++) {
        if (GetPassProtonScoreCut(sec_proton_scores1[i], tree_Q2)) count++;
    }
    return count;
}

int CVUniverse::GetTrueProtonCount() const {
    int genie_n_protons = 0;

    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    std::vector<double> mc_FSPartE = GetVecDouble("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");

    for (int i = 0; i < mc_nFSPart; i++) {
        int pdg = mc_FSPartPDG[i];
        double energy = mc_FSPartE[i];
        double KEp = energy - MinervaUnits::M_p;
        // if( pdg == 2212         &&
        //     KEp  > m_proton_ke_cut ) genie_n_protons++;
        if (pdg == 2212) genie_n_protons++;
    }

    return genie_n_protons;
}

double CVUniverse::GetProtonScore(int index) const {
    if (index == 0) return GetPrimaryProtonScore();
    int n_sec_proton_scores = GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores_sz").c_str());
    assert(index <= n_sec_proton_scores);
    return GetVecElem(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores").c_str(), index-1);
}

// ----------------------------- Recoil Variables ----------------------------

// HMS 4-20-2024 - implement (or not) new
double CVUniverse::ApplyCaloTuning(double calRecoilE) const {
    // for antineutrino do nothing;
    if (m_analysis_neutrino_pdg == -14) {
        //return AntiNu_tracker.eCorrection(calRecoilE * MeVGeV) / MeVGeV;
        return calRecoilE;
    } // else
    //return Nu_tracker.eCorrection(calRecoilE * MeVGeV) / MeVGeV;
        return calRecoilE; // also do nothing here 
}

int CVUniverse::SetRecoilBranch(NuConfig RecoilBranchConfig, bool print) {
    if (_is_recoil_branch_set) {
        std::cout << "WARNING: YOU ATTEMPTED TO RECOIL BRANCH A SECOND TIME. "
                  << "THIS IS NOT ALLOWED FOR CONSISTENCY." << std::endl;
        return 0;
    } else {
        m_recoil_branch = RecoilBranchConfig.GetString("recoil_branch");
        _is_recoil_branch_set = true;
        if (print) RecoilBranchConfig.Print();
        return 1;
    }
}
std::string CVUniverse::GetRecoilBranchName() {
    return m_recoil_branch;
}

// double CVUniverse::GetCalRecoilEnergy() const {
//     bool neutrinoMode = GetAnalysisNuPDG() > 0;
//     if (neutrinoMode)
//         return (GetDouble("nonvtx_iso_blobs_energy") + GetDouble("dis_id_energy"));  // several definitions of this, be careful
//     else {
//         // if(GetVecDouble("recoil_summed_energy").size()==0) return -999.; // protect against bad input,
//         // return (GetVecDouble("recoil_summed_energy")[0] - GetDouble("recoil_energy_nonmuon_vtx100mm"));
//         return GetDouble("recoil_energy_nonmuon_nonvtx0mm"); // old default
//         // return GetDouble(m_recoil_branch);
//     }
// }

double CVUniverse::GetVertexEnergyGeV() const {
    // Get's the energy inside the 100mm radius around the vertex, TODO: does this need calo tuning?
    return (GetDouble("recoil_energy_nonmuon_nonvtx0mm") - GetDouble("recoil_energy_nonmuon_nonvtx100mm"));
}

double CVUniverse::GetRecoilEnergy100mmGeV() const {
    return GetDouble("recoil_energy_nonmuon_nonvtx100mm")*MeVGeV;
}

double CVUniverse::GetCalRecoilEnergy() const {
    // if (!_is_recoil_branch_set) {

    // }
    // return GetDouble("recoil_energy_nonmuon_nonvtx0mm");
    return GetDouble(m_recoil_branch.c_str());
}

double CVUniverse::GetCalRecoilEnergyGeV() const { return CVUniverse::GetCalRecoilEnergy() * MeVGeV; }
double CVUniverse::GetNonCalRecoilEnergy() const { return 0; }  // not certain why I want to implement this but there ya go.
double CVUniverse::GetNonCalRecoilEnergyGeV() const { return GetNonCalRecoilEnergy() * MeVGeV; }
double CVUniverse::GetRecoilEnergyGeV() const { return GetRecoilEnergy() * MeVGeV; }                       // GetCalRecoilEnergy()?
double CVUniverse::GetTrueRecoilEnergyGeV() const { return CVUniverse::GetTrueQ0GeV(); }                   // need this?
double CVUniverse::GetTrueLog10RecoilEnergyGeV() const { return std::log10(CVUniverse::GetTrueQ0GeV()); }  // need this?
double CVUniverse::GetLog10RecoilEnergyGeV() const { return std::log10(GetRecoilEnergy()) - 3.; }

double CVUniverse::GetCalibRecoilEnergyGeV() const { 
    // double recoil = 2 * GetRecoilEnergyGeV();
    // // based off poly fit to EAvail with neutrons, intercept forced to zero
    // return -1.808 * recoil * recoil * recoil + 1.5041 * recoil * recoil + 0.9963 * recoil;
    double recoil = 2 * GetRecoilEnergyGeV();
    // based off poly fit to EAvail with neutrons, intercept forced to zero
    return 3.1958 * recoil * recoil * recoil -2.3571 * recoil * recoil + 1.9268 * recoil;

}  // This is really rudimentary, to be used with EAvailWNeutrons

// return CVUniverse::GetCalRecoilEnergy();
// std::cout << GetRecoilEnergy()*MeVGeV <<  " " << std::log10(GetRecoilEnergy()) << std::log10(GetRecoilEnergy())  - 3. << std::endl;

// double CVUniverse::GetOldTrueQ0GeV() const {
// 	static std::vector<double> mc_incomingPartVec;
// 	static std::vector<double> mc_primFSLepton;
// 	mc_incomingPartVec = GetVecDouble("mc_incomingPartVec");
// 	mc_primFSLepton = GetVecDouble("mc_primFSLepton");
// 	double q0 = mc_incomingPartVec[3] - mc_primFSLepton[3];
// return q0*MeVGeV;
// }

//Trying weird offset recoil
double CVUniverse::GetOffsetRecoilEnergyGeV() const { return CVUniverse::GetRecoilEnergyGeV() - 0.025; }

double CVUniverse::GetEAvailDropCandsGeV() const {
    // Take recoil and remove the neutron blob energy from it
    double recoil = GetRecoilEnergyGeV();  // regular recoil
    if (GetNMADBlobs() == 0 || recoil > 0.5)
        // std::cout << "edep = 0" << std::endl;
        return recoil;

    // double edepGeV = GetTotNeutBlobEGeV();
    // return recoil - edepGeV;

    double edep = 0.0;


    // if (neutevent->GetNNeutCands() == 0) return recoil;
    if (m_neutevent->GetNNeutCands() == 0) return recoil;
    for (unsigned int i = 0; i < m_neutevent->GetNNeutCands(); i++) {
        // if (i == 1 && recoil > 0.2) break;
        // if (i == m_maxNCands_neutron) break;  // defaults to 9999
        // edep += neutevent->GetNeutCand(i)->GetCandRecoEDep();
        edep += m_neutevent->GetNeutCand(i)->GetCandRecoEDep();
    }
    // if (edep != 0)
        // std::cout << "edep = " << edep << std::endl;
    // double edep = GetTotNeutBlobEGeV(recoil);
    return recoil - edep * MeVGeV;
}

double CVUniverse::GetEAvailGeV() const {
    // Take recoil and remove the neutron blob energy from it
    double recoil = GetRecoilEnergyGeV();  // regular recoil
    // if (GetNMADBlobs() == 0 || recoil > 0.5) return recoil;

    if (GetNMADBlobs() == 0) return recoil;
    if (m_neutevent->GetNNeutCands() == 0) return recoil;
    double edep = 0.0;
    for (unsigned int i = 0; i < m_neutevent->GetNNeutCands(); i++) {
        edep += m_neutevent->GetNeutCand(i)->GetCandRecoEDep();
    }
    // if (edep != 0)
    // std::cout << "edep = " << edep << std::endl;
    // double edep = GetTotNeutBlobEGeV(recoil);
    return recoil - edep * MeVGeV;
}

// double CVUniverse::GetEAvailFromTracksGeV() const {
//     if (CVUniverse::GetMultiplicity() < 2) {
//             return CVUniverse::GetEAvailGeV();
//     }
//     // This adds up all the tracked proton KE, plus the blobs from protons
//     double total = 0.0;
//     double trackE = 0.0;
//     // Add trackE's first
//     double primary_T = CVUniverse::GetProtonTfromdEdx(0);
//     if (primary_T > 0.0) trackE += primary_T;

//     int n_sec_proton_scores = GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores_sz").c_str());
//     if (n_sec_proton_scores > 0) {
//         for (int i = 0; i < n_sec_proton_scores; i++) {
//             if (CVUniverse::GetProtonTfromdEdx(i + 1) > 0.0) trackE += CVUniverse::GetProtonTfromdEdx(i + 1);
//         }
//     }
//     if (trackE == 0.0) return CVUniverse::GetEAvailGeV();
//     total += trackE;
//     // Now add blobs
//     if (m_neutevent->GetNProtonCands() == 0) return total * MeVGeV;
//     for (unsigned int i = 0; i < m_neutevent->GetNProtonCands(); i++) {
//         total += m_neutevent->GetProtonCand(i)->GetCandRecoEDep();
//     }
//     return total * MeVGeV;
// }

double CVUniverse::GetEAvailFromTracksGeV() const {
    if (CVUniverse::GetMultiplicity() < 2) {
        return CVUniverse::GetEAvailGeV();
    }
    // This adds up all the tracked proton KE, plus the blobs from protons
    double total = 0.0;
    double trackE = 0.0;
    // Add trackE's first
    double primary_T = CVUniverse::GetProtonCalibE(0);
    if (primary_T > 0.0) trackE += primary_T;

    int n_sec_proton_scores = GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores_sz").c_str());
    if (n_sec_proton_scores > 0) {
        for (int i = 0; i < n_sec_proton_scores; i++) {
            if (CVUniverse::GetProtonCalibE(i + 1) > 0.0) trackE += CVUniverse::GetProtonCalibE(i + 1);
        }
    }
    if (trackE == 0.0) return CVUniverse::GetEAvailGeV();
    total += trackE;
    // Now add blobs
    if (m_neutevent->GetNProtonCands() == 0) return total * MeVGeV;
    for (unsigned int i = 0; i < m_neutevent->GetNProtonCands(); i++) {
        total += m_neutevent->GetProtonCand(i)->GetCandRecoEDep();
    }
    double ret = total * MeVGeV;
    if (ret > GetEAvailGeV()) return ret;
    return GetEAvailGeV();
}

double CVUniverse::GetERemovedGeV() const {
    if (GetNMADBlobs() == 0) {
        return 0.0;
        // return 0.001;
    }
    if (m_neutevent->GetNNeutCands() == 0) {
        return 0.0;
        // return 0.001;
    }
    double edep = 0.0;
    for (unsigned int i = 0; i < m_neutevent->GetNNeutCands(); i++) {
        edep += m_neutevent->GetNeutCand(i)->GetCandRecoEDep();
    }
    // if (edep == 0.0) edep += 1.0;
    return edep * MeVGeV;
}

double CVUniverse::GetERemovedFromTruthBlobsGeV() const {
    if (GetNMADBlobs() == 0) return 0.001;
    if (m_neutevent->GetNTrueNeutCands() == 0) return 0.001;
    double edep = 0.0;
    for (unsigned int i = 0; i < m_neutevent->GetNTrueNeutCands(); i++) {
        edep += m_neutevent->GetTrueNeutCand(i)->GetCandRecoEDep();
    }
    if (edep == 0.0) edep += 1.0;
    return edep * MeVGeV;
}

double CVUniverse::GetERemovedEAvailRatio() const {
    if (CVUniverse::GetEAvailGeV() == 0) return -1;
    // if (CVUniverse::GetERemovedGeV() == 0) return 0.0;
    return CVUniverse::GetERemovedGeV() / CVUniverse::GetEAvailGeV();
}

double CVUniverse::GetTrueERemovedEAvailRatio() const {
    if (CVUniverse::GetTrueEAvailGeV() == 0) return -1;
    // if (CVUniverse::GetERemovedGeV() == 0) return 0.0;
    return CVUniverse::GetERemovedGeV() / CVUniverse::GetTrueEAvailGeV();
}

double CVUniverse::GetERemovedRecoilRatio() const {
    if (CVUniverse::GetRecoilEnergyGeV() == 0) return 100000.;
    // if (CVUniverse::GetERemovedGeV() == 0) return 0.0;
    return CVUniverse::GetERemovedGeV() / CVUniverse::GetRecoilEnergyGeV();
}

double CVUniverse::GetEExcessGeV() const {
    // This is the excess energy left in EAvail reco from recoil i.e., neutron activity that wasn't removed
    // This requires true level info from MC
    if (GetNMADBlobs() == 0) {
        return 0.0;
        // return 0.001;
    }
    if (m_neutevent->GetNProtonCands() == 0) {
        return 0.0;
        // return 0.001;
    }
    double edep = 0.0;
    for (unsigned int i = 0; i < m_neutevent->GetNProtonCands(); i++) {
        int pid = m_neutevent->GetProtonCand(i)->GetCandTruthTopPID(); 
        // check if blob id'd as proton is a neutron, muon, or non genie blob
        // if (pid == 2112 || abs(pid) == 13 || pid == 0)
        if (pid != 2212)
            edep += m_neutevent->GetProtonCand(i)->GetCandRecoEDep();
    }
    if (edep * MeVGeV > GetEAvailGeV())
        std::cout << "EExcess greater than eavail\t" << edep * MeVGeV << "\t" << GetEAvailGeV() << std::endl;
    // if (edep == 0.0) edep += 1.0;
    return edep * MeVGeV;
}

double CVUniverse::GetEExcessERemovedRatio() const {
    if (CVUniverse::GetERemovedGeV() == 0) {
        return -1.0;
    }
    double ratio = CVUniverse::GetEExcessGeV() / CVUniverse::GetERemovedGeV();
    if (ratio == 0.0) return -1.0;
    return ratio;
}

double CVUniverse::GetVisEMissingGeV() const {
    // This is the visible energy that should not have been removed but was e.g., visible proton blobs misID'd as neutrons
    // This requires true level info from MC
    double edep = 0.0;
    if (GetNMADBlobs() == 0) {
        return 0.0;
        // return 0.001;
    }
    int nneutcands = m_neutevent->GetNNeutCands();
    if (nneutcands == 0) {
        return 0.0;
        // return 0.001;
    }
    for (unsigned int i = 0; i < nneutcands; i++) {
        if (m_neutevent->GetNeutCand(i)->GetCandTruthTopPID() == 2212) {
            edep += m_neutevent->GetNeutCand(i)->GetCandRecoEDep();
        }
    }
    // if (edep == 0.0) edep += 1.0;
    return edep * MeVGeV;

    // int ntrueneutcands = m_neutevent->GetNTrueNeutCands();
    // if (ntrueneutcands == 0) return 0.001;

    // if (nneutcands == 0) {
    //     for (unsigned int i = 0; i < ntrueneutcands; i++) {
    //         edep += m_neutevent->GetTrueNeutCand(i)->GetCandRecoEDep();
    //     }
    //     if (edep == 0.0) edep += 1.0;
    //     return edep * MeVGeV;
    // }

    // std::vector<int> blobids = {};
    // for (unsigned int i = 0; i < nneutcands; i++) {
    //     blobids.push_back(m_neutevent->GetNeutCand(i)->GetCandBlobID());
    // }
    // for (unsigned int i = 0; i < ntrueneutcands; i++) {
    //     if (find(blobids.begin(),blobids.end(),m_neutevent->GetTrueNeutCand(i)->GetCandBlobID()) != blobids.end())
    //         edep += m_neutevent->GetTrueNeutCand(i)->GetCandRecoEDep();
    // }
    // if (edep == 0.0) edep += 1.0;
    // return edep * MeVGeV;
}

double CVUniverse::GetVisResidualGeV() const {
    // This measures how much the excess and visible missing energy cancel each other out
    return CVUniverse::GetEExcessGeV() - CVUniverse::GetVisEMissingGeV();
}

double CVUniverse::GetEAvailFromTruthBlobsGeV() const {
    // This is the Eavail calculation if you perfectly selected all the non proton blobs
    // This requires true level info from MC

    double recoil = GetRecoilEnergyGeV();  // regular recoil
    if (GetNMADBlobs() == 0) return recoil;
    if (m_neutevent->GetNTrueNeutCands() == 0) return recoil;
    double edep = 0.0;
    for (unsigned int i = 0; i < m_neutevent->GetNTrueNeutCands(); i ++) {
        edep += m_neutevent->GetTrueNeutCand(i)->GetCandRecoEDep();
    }

    return recoil - edep * MeVGeV;
}

double CVUniverse::GetInvisEMissingGeV() const {
    // This is the risidual from true EAvail minus the reco EAvail calculated from true blobs
    // This is the invisible energy not included in reco Eavail
    // This requires true level info from MC

    return GetTrueEAvailGeV() - GetEAvailFromTruthBlobsGeV();
}

double CVUniverse::GetEAvailTotalResidualGeV() const {
    return CVUniverse::GetVisResidualGeV() - CVUniverse::GetInvisEMissingGeV();
}

double CVUniverse::GetEAvailFromBlobsGeV() const {
    if (GetNMADBlobs() == 0) return 0.0;
    double eavail = 0.0;
    std::vector<double> edeps = GetVec<double>((GetAnaToolName()+"_BlobTotalE").c_str());
    for (unsigned int i = 0; i < GetNMADBlobs(); i++) {
        eavail += edeps[i];
    }
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetNeutEvent();

    // if (neutevent->GetNNeutCands() == 0) return eavail * MeVGeV;
    if (m_neutevent->GetNNeutCands() == 0) return eavail * MeVGeV;
    for (unsigned int i = 0; i < m_neutevent->GetNNeutCands(); i++) {
        // if (i == 1 && recoil > 0.3) break;
        if (i == m_maxNCands_neutron) break;  // defaults to 9999
        // eavail -= neutevent->GetNeutCand(i)->GetCandRecoEDep();
        eavail -= m_neutevent->GetNeutCand(i)->GetCandRecoEDep();
    }
    return eavail * MeVGeV;
}

double CVUniverse::GetSumProtonKEGeV() const {
    // This adds up all the tracked proton KE, plus the blobs from protons
    double total = 0.0;
    double trackE = 0.0;
    // Add trackE's first 
    if (CVUniverse::GetMultiplicity() >= 2){
        int n_sec_proton_scores = GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores_sz").c_str());
        // trackE += CVUniverse::GetTotalProtonEnergy(0);  // This includes clusters at the end of the track
        // TODO: maybe should just take the track T and use the blobs to handle the energies for clusters? Use below instead
        trackE += CVUniverse::GetProtonTfromdEdx(0);

        // This is from the calo and has calo constraint on it
        // trackE += GetDouble(std::string(MinervaUniverse::GetTreeName() + "_proton_calib_energy").c_str());
        if (n_sec_proton_scores > 0) {
            for (int i = 0; i < n_sec_proton_scores; i++) {
                // trackE += CVUniverse::GetTotalProtonEnergy(i);  // This includes clusters at the end of the track
                // TODO: maybe should just take the track T and use the blobs to handle the energies for clusters? Use below instead
                trackE += CVUniverse::GetProtonTfromdEdx(i+1);
            // for (int i = 0; i < n_sec_proton_scores; i++) {

                // same as calib_energy in primary
                // trackE += GetVecElem(std::string(MinervaUniverse::GetTreeName() + "sec_protons_T_fromCalo").c_str(),i); 
            }
        }
    }
    total += trackE;
    // Now add blobs
    if (m_neutevent->GetNProtonCands() == 0) return total * MeVGeV;
    for (unsigned int i = 0; i < m_neutevent->GetNProtonCands(); i ++) {
        total += m_neutevent->GetProtonCand(i)->GetCandRecoEDep();
    }
    return total * MeVGeV;
}

double CVUniverse::GetEAvailLeadingBlobGeV() const {
    // Take recoil and remove the neutron blob energy from it
    double recoil = GetRecoilEnergyGeV();  // regular recoil
    // std::vector<std::unique_ptr<NeutronMultiplicity::NeutCand>>& neutcands = GetNeutEvent()->GetNeutCands();
    // double neutblobE = neutcands[0]->m_recoEDep * MeVGeV;
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetNeutEvent();
    // double neutblobE = neutevent->GetNeutCand(0)->GetCandRecoEDep() * MeVGeV;
    double neutblobE = m_neutevent->GetNeutCand(0)->GetCandRecoEDep() * MeVGeV;

    return (recoil - neutblobE);
}

// The following is diff from above by using the blobs we cut on 
double CVUniverse::GetEAvailNoNonVtxBlobsGeV() const {
    double totblobE = 0.;
    std::vector<double> blob_z_starts = GetVecDouble("nonvtx_iso_blobs_start_position_z_in_prong");
    std::vector<double> blobE = GetVecDouble("nonvtx_iso_blobs_energy_in_prong");
    for (int i = 0; i < GetInt("nonvtx_iso_blobs_energy_in_prong_sz"); i ++) {
        if (blob_z_starts[i] > m_min_blob_zvtx)
            totblobE += blobE[i] * MeVGeV;
    }
    return GetRecoilEnergyGeV() - totblobE;
}

double CVUniverse::GetTrueQ3GeV() const {
    static std::vector<double> mc_incomingPartVec;
    static std::vector<double> mc_primFSLepton;
    mc_incomingPartVec = GetVecDouble("mc_incomingPartVec");
    mc_primFSLepton = GetVecDouble("mc_primFSLepton");
    double px = mc_primFSLepton[0] - mc_incomingPartVec[0];
    double py = mc_primFSLepton[1] - mc_incomingPartVec[1];
    double pz = mc_primFSLepton[2] - mc_incomingPartVec[2];
    double q3 = std::sqrt(px * px + py * py + pz * pz);
    return q3 * MeVGeV;
}

double CVUniverse::GetTrueQ2GeV() const {
    double q3 = CVUniverse::GetTrueQ3GeV();
    double q0 = CVUniverse::GetTrueQ0GeV();
    return q3 * q3 - q0 * q0;
}

double CVUniverse::GetCorrectedEAvailGeV() const {
    // Based off Abbey's corrected Eavail here
    double E = GetDouble("recoil_energy_nonmuon_nonvtx0mm") * MeVGeV;
    double corrected_EAvailable = 0.00294575 + 0.6420878 * E + 1.44967454 * E * E - 0.79841303 * E * E * E + 0.18055716 * E * E * E * E;
    return corrected_EAvailable;
}

double CVUniverse::GetTrueEAvailGeV() const {
    double Eavail = 0.0;
    int pdgsize = GetInt("mc_nFSPart");
    for (int i = 0; i < pdgsize; i++) {
        int pdg = GetVecElem("mc_FSPartPDG", i);
        double energy = GetVecElem("mc_FSPartE", i);  // hopefully this is in MeV
        if (pdg == 2112)
            continue;  // Skip neutrons
        else if (abs(pdg) > 1e9)
            continue;  // ignore nuclear fragments
        else if (abs(pdg) == 11 || abs(pdg) == 13)
            continue;  // ignore leptons
        else if (abs(pdg) == 211)
            Eavail += energy - 139.57;  // subtracting pion mass to get Kinetic energy
        else if (pdg == 2212)
            Eavail += energy - 938.27;  // proton
            // Eavail += energy - MinervaUnits::M_p;
        else if (pdg == 111)
            Eavail += energy;  // pi0
        else if (pdg == 22)
            Eavail += energy;  // photons
        else if (pdg >= 2000)  // TODO: what is this?
            Eavail += energy - 938.27;
            // Eavail += energy - MinervaUnits::M_p;
        else if (pdg <= -2000)
            Eavail += energy + 938.27;
            // Eavail += energy + MinervaUnits::M_p;
        else
            Eavail += energy;
    }
    // return std::max(0.0, Eavail * MeVGeV);
    return Eavail * MeVGeV;
}

double CVUniverse::GetTrueEAvailAlphaDeutGeV() const {
    double Eavail = 0.0;
    int pdgsize = GetInt("mc_nFSPart");
    for (int i = 0; i < pdgsize; i++) {
        int pdg = GetVecElem("mc_FSPartPDG", i);
        double energy = GetVecElem("mc_FSPartE", i);  // hopefully this is in MeV
        if (pdg == 2112)
            continue;  // Skip neutrons
        else if (pdg == 1000020040)
            Eavail += energy - 3727.38;
        else if (pdg == 1000010020)
            Eavail += energy - 1875.61;
        else if (abs(pdg) > 1e9)
            continue;  // ignore nuclear fragments
        else if (abs(pdg) == 11 || abs(pdg) == 13)
            continue;  // ignore leptons
        else if (abs(pdg) == 211)
            Eavail += energy - 139.57;  // subtracting pion mass to get Kinetic energy
        else if (pdg == 2212)
            Eavail += energy - 938.27;  // proton
        // Eavail += energy - MinervaUnits::M_p;
        else if (pdg == 111)
            Eavail += energy;  // pi0
        else if (pdg == 22)
            Eavail += energy;  // photons
        else if (pdg >= 2000)  // TODO: what is this?
            Eavail += energy - 938.27;
        // Eavail += energy - MinervaUnits::M_p;
        else if (pdg <= -2000)
            Eavail += energy + 938.27;
        // Eavail += energy + MinervaUnits::M_p;
        else
            Eavail += energy;
    }
    // return std::max(0.0, Eavail * MeVGeV);
    return Eavail * MeVGeV;
}
double CVUniverse::GetTrueEAvailWithRemovalGeV() const {
    // This one removes the 25 MeV from protons/neutrons
    double Eavail = 0.0;
    int pdgsize = GetInt("mc_nFSPart");
    int n_protons = 0;
    int n_neutrons = 0;
    for (int i = 0; i < pdgsize; i++) {
        int pdg = GetVecElem("mc_FSPartPDG", i);
        double energy = GetVecElem("mc_FSPartE", i);  // hopefully this is in MeV
        if (pdg == 2112) {
            n_protons += 1;
            n_neutrons;  // Skip neutrons
        }
        else if (abs(pdg) > 1e9)
            continue;  // ignore nuclear fragments
        else if (abs(pdg) == 11 || abs(pdg) == 13)
            continue;  // ignore leptons
        else if (abs(pdg) == 211)
            Eavail += energy - 139.57;  // subtracting pion mass to get Kinetic energy
        else if (pdg == 2212) {
            Eavail += energy - 938.27;  // proton
            n_protons += 1;
        }
        // Eavail += energy - MinervaUnits::M_p;
        else if (pdg == 111)
            Eavail += energy;  // pi0
        else if (pdg == 22)
            Eavail += energy;  // photons
        else if (pdg >= 2000)  // TODO: what is this?
            Eavail += energy - 938.27;
        // Eavail += energy - MinervaUnits::M_p;
        else if (pdg <= -2000)
            Eavail += energy + 938.27;
        // Eavail += energy + MinervaUnits::M_p;
        else
            Eavail += energy;
    }
    if (n_protons >= 1 && CVUniverse::GetMCIntType() == 2) {
        // For resonance events remove 25 MeV if there are protons, if there's a neutron, it will share that energy
        double tmp_removal = 0;
        tmp_removal = n_neutrons >= 1 ? 12.5 : 25.0;
        Eavail -= tmp_removal;
    }
    return std::max(0.0, Eavail * MeVGeV);
    // return Eavail * MeVGeV;
}

double CVUniverse::GetTrueEAvailWithNeutronsGeV() const {
    double Eavail = 0.0;
    int pdgsize = GetInt("mc_nFSPart");
    for (int i = 0; i < pdgsize; i++) {
        int pdg = GetVecElem("mc_FSPartPDG", i);
        double energy = GetVecElem("mc_FSPartE", i);  // hopefully this is in MeV
        if (pdg == 2112)
            Eavail += (energy - 939.56);  // DON'T skip neutrons
        else if (abs(pdg) > 1e9)
            continue;  // ignore nuclear fragments
        else if (abs(pdg) == 11 || abs(pdg) == 13)
            continue;  // ignore leptons
        else if (abs(pdg) == 211)
            Eavail += energy - 139.5701;  // subtracting pion mass to get Kinetic energy
        else if (pdg == 2212)
            Eavail += energy - 938.27;  // proton
        else if (pdg == 111)
            Eavail += energy;  // pi0
        else if (pdg == 22)
            Eavail += energy;  // photons
        else if (pdg >= 2000)  // TODO: what is this?
            Eavail += energy - 938.27;
        else if (pdg <= -2000)
            Eavail += energy + 938.27;
        else
            Eavail += energy;
    }
    // return std::max(0.0, Eavail * MeVGeV);
    return Eavail * MeVGeV;
}

double CVUniverse::GetTrueEAvailWiggledGeV() const {
    double Eavail = 0.0;
    int pdgsize = GetInt("mc_nFSPart");
    for (int i = 0; i < pdgsize; i++) {
        int pdg = GetVecElem("mc_FSPartPDG", i);
        double energy = GetVecElem("mc_FSPartE", i);  // hopefully this is in MeV
        if (pdg == 2112)
            continue;  // Skip neutrons
        else if (abs(pdg) > 1e9)
            continue;  // ignore nuclear fragments
        else if (abs(pdg) == 11 || abs(pdg) == 13)
            continue;  // ignore leptons
        else if (abs(pdg) == 211)
            Eavail += energy - 139.5701;  // subtracting pion mass to get Kinetic energy
        else if (pdg == 2212)
            Eavail += energy - 938.27201;  // proton
        else if (pdg == 111)
            Eavail += energy;  // pi0
        else if (pdg == 22)
            Eavail += energy;  // photons
        else if (pdg >= 2000)  // TODO: what is this?
            Eavail += energy - 938.27201;
        else if (pdg <= -2000)
            Eavail += energy + 938.27201;
        else
            Eavail += energy;
    }
    if (Eavail<=0)
        Eavail += abs(TMath::Gaus(0.0, 50.0));
    // return std::max(0.0, Eavail * MeVGeV);
    return Eavail * MeVGeV;
}

double CVUniverse::GetTrueSumProtonKEGeV() const {
    double total = 0.0;
    int pdgsize = GetInt("mc_nFSPart");
    for (int i = 0; i < pdgsize; i++) {
        int pdg = GetVecElem("mc_FSPartPDG", i);
        double energy = GetVecElem("mc_FSPartE", i);  // hopefully this is in MeV
        if (pdg == 2212) 
            total += energy - 938.27;
        else continue;
    }
    return total * MeVGeV;
}

double CVUniverse::GetEAvailResolutionGeV() const { // Hard coding to double check issues 
    return (CVUniverse::GetRecoilEnergyGeV() - CVUniverse::GetTrueEAvailGeV());
}

double CVUniverse::GetEAvailWithNeutronsResolutionGeV() const {  // Hard coding to double check issues
    return (CVUniverse::GetRecoilEnergyGeV() - CVUniverse::GetTrueEAvailWithNeutronsGeV());
}

// ----------------------------- Other Variables -----------------------------

//  virtual double GetWgenie() const { return GetDouble("mc_w"); }
int CVUniverse::GetIntType() const {
    return GetInt(std::string(MinervaUniverse::GetTreeName() + "_intType").c_str());
}
int CVUniverse::GetMCIntType() const { return GetInt("mc_intType"); }
int CVUniverse::GetTruthNuPDG() const { return GetInt("mc_incoming"); }
int CVUniverse::GetCurrent() const { return GetInt("mc_current"); }

double CVUniverse::GetTpiGeV(const int hadron) const {
    double TLA = GetVecElem("hadron_track_length_area", hadron);
    return (2.3112 * TLA + 37.03) * MeVGeV;  // what are these numbers
}


// --------------------- Quantities only needed for cuts ---------------------
// Although unlikely, in principle these quanties could be shifted by a
// systematic. And when they are, they'll only be shifted correctly if we
// write these accessor functions.
bool CVUniverse::IsMinosMatchMuon() const { return GetInt("muon_is_minos_match_track") == -1; }
// does this flip for neutrino?
// This isn't even used anymore, there's something else. This is left over from Amit's analysis

int CVUniverse::GetNuHelicity() const {
    return GetInt(std::string(MinervaUniverse::GetTreeName() + "_nuHelicity").c_str());
}
double CVUniverse::GetCurvature() const {
    return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_minos_trk_qp").c_str());
}

double CVUniverse::GetTrueCurvature() const { return 0.0; }
int CVUniverse::GetTDead() const { return GetInt("tdead"); }
// Dead electronics, a rock muon removal technique. Amit's analysis doesn't have
// that cut most likely. Not even in that tuple, only reason it survives is bc it's
// not called anymore. Can't find it? Just a hard coded constant in CCQENuCutsNSF.h

// These cuts are already made in the CCQENu AnaTuple, may be unnecessary
ROOT::Math::XYZTVector CVUniverse::GetVertex() const {
    ROOT::Math::XYZTVector result;
    result.SetCoordinates(GetVec<double>("vtx").data());
    return result;
}

// 1-d apothems for cuts

double CVUniverse::GetApothemY() const {  // this should be less than apothem cut
    const double fSlope = 1. / sqrt(3.);
    std::vector<double> vertex = GetVec<double>("vtx");
    return (fabs(vertex[1]) + fSlope * fabs(vertex[0])) * sqrt(3.) / 2.;
}

double CVUniverse::GetApothemX() const {  // this should be less than apothem cut
    std::vector<double> vertex = GetVec<double>("vtx");
    return fabs(vertex[0]);
}

double CVUniverse::GetTrueApothemY() const {  // this should be less than apothem cut
    const double fSlope = 1. / sqrt(3.);
    std::vector<double> vertex = GetVec<double>("mc_vtx");
    return (fabs(vertex[1]) + fSlope * fabs(vertex[0])) * sqrt(3.) / 2.;
}

double CVUniverse::GetTrueApothemX() const {  // this should be less than apothem cut
    std::vector<double> vertex = GetVec<double>("mc_vtx");
    return fabs(vertex[0]);
}

double CVUniverse::GetXVertex() const {
    std::vector<double> tmp = GetVec<double>("vtx");
    return tmp[0];
}

double CVUniverse::GetYVertex() const {
    std::vector<double> tmp = GetVec<double>("vtx");
    return tmp[1];
}

double CVUniverse::GetZVertex() const {
    std::vector<double> tmp = GetVec<double>("vtx");
    return tmp[2];
}

ROOT::Math::XYZTVector CVUniverse::GetTrueVertex() const {
    ROOT::Math::XYZTVector result;
    result.SetCoordinates(GetVec<double>("mc_vtx").data());
    return result;
}

double CVUniverse::GetTrueXVertex() const {
    std::vector<double> tmp = GetVec<double>("mc_vtx");
    return tmp[0];
}

double CVUniverse::GetTrueYVertex() const {
    std::vector<double> tmp = GetVec<double>("mc_vtx");
    return tmp[1];
}
double CVUniverse::GetTrueZVertex() const {
    std::vector<double> tmp = GetVec<double>("mc_vtx");
    return tmp[2];
}

// Some stuff Heidi added to test out some issues with the NTuples

int CVUniverse::GetRun() const { return GetInt("ev_run"); }
int CVUniverse::GetSubRun() const { return GetInt("ev_subrun"); }
int CVUniverse::GetGate() const { return GetInt("ev_gate"); }
int CVUniverse::GetTrueRun() const { return GetInt("mc_run"); }
int CVUniverse::GetTrueSubRun() const { return GetInt("mc_subrun"); }
int CVUniverse::GetTrueGate() const { return GetInt("mc_nthEvtInFile") + 1; }  // not certain if this is stored

// --------------------- put cut functions here ---------------------------------

int CVUniverse::GetGoodRecoil() const {  // implement Cheryl's cut
    double Q2 = CVUniverse::GetQ2QEGeV();
    double recoil = CVUniverse::GetRecoilEnergyGeV();
    double offset = 0.05;
    if (Q2 < 0.175)
        return (recoil <= 0.08 + offset);
    else if (Q2 < 1.4)
        return (recoil <= 0.03 + 0.3 * Q2 + offset);
    else
        return (recoil <= 0.45 + offset);  // antinu
}

int CVUniverse::GetTruthIsCC() const { return CVUniverse::GetCurrent() == 1; }

// helper function
bool CVUniverse::passTrueCCQELike(bool neutrinoMode, std::vector<int> mc_FSPartPDG, std::vector<double> mc_FSPartE, int mc_nFSPart, double proton_KECut) const {
    int genie_n_muons = 0;
    int genie_n_antimuons = 0;
    double protonKECut = proton_KECut;
    for (int i = 0; i < mc_nFSPart; i++) {
        int pdg = mc_FSPartPDG[i];
        int abs_pdg = abs(pdg);
        double energy = mc_FSPartE[i];
        double KEp = energy - MinervaUnits::M_p;

        // implement 120 MeV KE cut, if needed
        // The photon energy cut is hard-coded at 10 MeV at present. We're happy to make it general, if the need arises !

        if (abs_pdg == 211 ||  // Charged Pions            Pions
            pdg == 111)
            return 0;                // Neutral Pions            Pions
        else if (abs_pdg == 3112 ||  // Sigma- and Sigma~+      Strange Baryons
                 abs_pdg == 3122 ||  // Lambda0 and Lambda~0    Strange Baryons
                 abs_pdg == 3212 ||  // Sigma0 and Sigma~0      Strange Baryons
                 abs_pdg == 3222)
            return 0;  // Sigma+ and Sigma~-      Strange Baryons
        else if (energy > m_photon_energy_cut &&
                 pdg == 22)
            return 0;               // Photons > Energy Cut
        else if (pdg == 130 ||      // KL0                     Strange Mesons
                 pdg == 310 ||      // KS0                     Strange Mesons
                 abs_pdg == 311 ||  // K0 and K~0              Strange Mesons
                 abs_pdg == 313 ||  // K*(892)0 and K*(892)~0  Strange Mesons
                 abs_pdg == 321 ||  // K+ and K-               Strange Mesons
                 abs_pdg == 323)
            return 0;                // K*(892)+ and K*(892)-   Strange Mesons
        else if (abs_pdg == 4112 ||  // Sigma_c0 and Sigma_c~0   Charmed Baryons
                 abs_pdg == 4122 ||  // Lambda_c+ and Lambda_c~- Charmed Baryons
                 abs_pdg == 4212 ||  // Sigma_c+ and Sigma_c~-   Charmed Baryons
                 abs_pdg == 4222)
            return 0;               // Sigma_c++ and Sigma_c~-- Charmed Baryons
        else if (abs_pdg == 411 ||  // D+ and D-                Charned Mesons
                 abs_pdg == 421)
            return 0;  // D0 and D~0               Charmed Mesons
        else if (!neutrinoMode &&
                 pdg == 2212 &&
                 KEp > protonKECut)
            return 0;  // For antinus, no protons > cut-off KE
        else if (pdg == 13)
            genie_n_muons++;
        else if (pdg == -13)
            genie_n_antimuons++;
        // Intermediate muon counts check
        if (genie_n_muons + genie_n_antimuons > 1) return 0;
    }
    /*
    bool passes = 1;
    if( neutrinoMode ) {
            for(int i = 0; i < mc_nFSPart; i++) {
                    int pdg =  mc_FSPartPDG[i];
                    double energy = mc_FSPartE[i];

                    if( pdg == 13 ) { // muon
                            genie_n_muons++;
                            if( genie_n_muons > 1 ) return 0;
                            else continue;
                    }
                    else if( pdg == 2112 ) continue; // neutrons allowed
                    else if( pdg == 2212 ) continue; // protons allowed
                    else if( pdg == 22 && energy <= m_photon_energy_cut ) continue; // low energy photons allowed
                    else return 0; // not other pdgs allowed

            }
    }
    else {
            for(int i = 0; i < mc_nFSPart; i++) {
                    int pdg =  mc_FSPartPDG[i];
                    double energy = mc_FSPartE[i];
                    double KEp = energy - MinervaUnits::M_p;

                    if( pdg == -13 ) { // antimuon
                            genie_n_muons++;
                            if( genie_n_muons > 1 ) return 0; // Check muon count
                            continue;
                    }
                    else if( pdg == 2112 ) continue; // neutron
                    else if( pdg == 2212 && KEp <= protonKECut ) continue; // proton <= proton KE cut
                    else if( pdg == 22 && energy <= m_photon_energy_cut ) continue; // low energy photons
                    else return 0; // not other pdgs allowed
            }
    }
    */
    if ((neutrinoMode && genie_n_muons == 0) ||
        (!neutrinoMode && genie_n_antimuons == 0))
        return 0;
    else
        return 1;
}

double CVUniverse::GetMaxProtonTrueKE() const {
    int mc_nFSPart = GetInt("mc_nFSPart");
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    std::vector<double> mc_FSPartE = GetVecDouble("mc_FSPartE");
    double KEmax = -1.;
    for (int i = 0; i < mc_nFSPart; i++) {
        int pdg = mc_FSPartPDG[i];
        if (pdg != 2212) continue;
        double energy = mc_FSPartE[i];
        double KEp = energy - MinervaUnits::M_p;
        //std::cout << "protonKE" << mc_nFSPart << " " << i << " "  << KEp << " " << KEmax << std::endl;
        if (KEp > KEmax) KEmax = KEp;
    }
    return KEmax;
}

int CVUniverse::GetTruthIsCCQELike() const {  // cut hardwired for now
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    std::vector<double> mc_FSPartE = GetVecDouble("mc_FSPartE");
    bool neutrinoMode = CVUniverse::GetTruthNuPDG() > 0;
    int mc_nFSPart = GetInt("mc_nFSPart");
    // int mc_incoming = GetInt("mc_incoming");
    bool passes = 0;  // Assume not CCQELike, if CC check
                      // if(GetInt("mc_current") == 1 && GetInt("mc_incoming") == m_analysis_neutrino_pdg) {
    // this code needs to be implemented via cuts.
    passes = (CVUniverse::passTrueCCQELike(neutrinoMode, mc_FSPartPDG, mc_FSPartE, mc_nFSPart, m_proton_ke_cut));
    //}

    return passes;
}

// all CCQElike without proton cut enabled

int CVUniverse::GetTruthIsCCQELikeAll() const {  // cut hardwired for now
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    std::vector<double> mc_FSPartE = GetVecDouble("mc_FSPartE");
    bool neutrinoMode = CVUniverse::GetTruthNuPDG() > 0;
    int mc_nFSPart = GetInt("mc_nFSPart");
    // int mc_incoming = GetInt("mc_incoming");
    // int mc_current = GetInt("mc_current");
    bool passes = (CVUniverse::passTrueCCQELike(neutrinoMode, mc_FSPartPDG, mc_FSPartE, mc_nFSPart, 1000000.));

    return passes;
}

// all ccqelike where neutron is highest energy nucleon
int CVUniverse::GetTruthIsCCQELikeAllNeutron() const {  // cut hardwired for now
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    std::vector<double> mc_FSPartE = GetVecDouble("mc_FSPartE");
    bool neutrinoMode = CVUniverse::GetTruthNuPDG() > 0;
    int mc_nFSPart = GetInt("mc_nFSPart");
    // int mc_incoming = GetInt("mc_incoming");
    // int mc_current = GetInt("mc_current");
    bool passes = (CVUniverse::passTrueCCQELike(neutrinoMode, mc_FSPartPDG, mc_FSPartE, mc_nFSPart, 1000000.));
    if (!passes) return false;
    double sum_Tp = 0.0;
    double sum_Tn = 0.0;
    for (int i = 0 ; i < mc_FSPartPDG.size(); i++) {
        int pdg = mc_FSPartPDG[i];
        if (pdg == 2212) {
            sum_Tp += mc_FSPartE[i] - 938.27;
        }
        if (pdg == 2112) {
            sum_Tn += mc_FSPartE[i] - 939.56;
        }
    }
    return sum_Tn > sum_Tp;
    // Check if proton is highest KE
    // double proton_maxKE = -9999.0;
    // double neutron_maxKE = -9999.0;
    // for (int i = 0; i < mc_FSPartPDG.size(); i++) {
    //     int pdg = mc_FSPartPDG[i];
    //     if (pdg == 2212) {  // proton
    //         if (mc_FSPartE[i] - 938.27 > 120.0) return false;
    //     }
    // }
    // return true;
    //     if (pdg != 2212 || pdg != 2112) continue;
    //     if (pdg == 2212) {  // proton
    //         if (mc_FSPartE[i] - 938.27 > proton_maxKE) proton_maxKE = mc_FSPartE[i] - 938.27;
    //     }
    //     if (pdg == 2112) {  // neutron
    //         if (mc_FSPartE[i] - 939.56 > neutron_maxKE) neutron_maxKE = mc_FSPartE[i] - 939.56;
    //     }
    // }
    // if (proton_maxKE <= neutron_maxKE) return true;
    // return false;
}

// all ccqelike where proton is highest energy nucleon
int CVUniverse::GetTruthIsCCQELikeAllProton() const {  // cut hardwired for now
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    std::vector<double> mc_FSPartE = GetVecDouble("mc_FSPartE");
    bool neutrinoMode = CVUniverse::GetTruthNuPDG() > 0;
    int mc_nFSPart = GetInt("mc_nFSPart");
    // int mc_incoming = GetInt("mc_incoming");
    // int mc_current = GetInt("mc_current");
    bool passes = (CVUniverse::passTrueCCQELike(neutrinoMode, mc_FSPartPDG, mc_FSPartE, mc_nFSPart, 1000000.));
    if (!passes) return false;
    double sum_Tp = 0.0;
    double sum_Tn = 0.0;
    for (int i = 0; i < mc_FSPartPDG.size(); i++) {
        int pdg = mc_FSPartPDG[i];
        if (pdg == 2212) {
            sum_Tp += mc_FSPartE[i] - 938.27;
        }
        if (pdg == 2112) {
            sum_Tn += mc_FSPartE[i] - 939.56;
        }
    }
    return sum_Tp >= sum_Tn;
    // Check if proton is highest KE
    // double proton_maxKE = -9999.0;
    // double neutron_maxKE = -9999.0;
    // for (int i = 0; i < mc_FSPartPDG.size(); i++) {
    //     int pdg = mc_FSPartPDG[i];
    //     if (pdg == 2212) { // proton
    //         if (mc_FSPartE[i] - 938.27 > 120.0) return true;
    //     }
    // }
    // return false;
    //     if (pdg != 2212 || pdg != 2112) continue;
    //     if (pdg == 2212) {  // proton
    //         if (mc_FSPartE[i] - 938.27 > proton_maxKE) proton_maxKE = mc_FSPartE[i] - 938.27;
    //     }
    //     if (pdg == 2112) {  // neutron
    //         if (mc_FSPartE[i] - 939.56 > neutron_maxKE) neutron_maxKE = mc_FSPartE[i] - 939.56;
    //     }
    // }
    // if (proton_maxKE > neutron_maxKE) return true;
    // return false;
}

int CVUniverse::GetTruthIsQELike() const {
    if (CVUniverse::GetTruthIsCCQELikeAll() == 1 &&
        CVUniverse::GetTruthNuPDG() == m_analysis_neutrino_pdg &&
        CVUniverse::GetCurrent() == 1)
        return 1;
    else
        return 0;
}

// For use in weight_warper cuts (though some other ones will also be used outside of here)

// Check if an event has more than two nucleons in the final state
int CVUniverse::GetTruthNNucleons() const {
    // returned value
    int nnucleons = 0;

    int mc_nFSPart = GetInt("mc_nFSPart");
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    for (int i = 0; i < mc_nFSPart; i++) {
        int pdg = mc_FSPartPDG[i];
        // just protons and neutrons
        if (pdg == abs(2212) || pdg == abs(2122)) {
            nnucleons++;
        }
    }
    return nnucleons;
}

// ------------------------------------------------------------------------------
// ----------------- Added by Sean for Neutrino ---------------------------------
// ------------------------------------------------------------------------------

// Interaction Vertex

int CVUniverse::GetHasInteractionVertex() const { return GetInt("has_interaction_vertex"); }

// Isolated Blobs
int CVUniverse::GetNBlobs() const {
    int n_blobs = 0;
    int kmax = GetInt("nonvtx_iso_blobs_start_position_z_in_prong_sz");
    std::vector<double> blob_z_starts = GetVecDouble("nonvtx_iso_blobs_start_position_z_in_prong");
    // counts blobs with zvertex greater than set value
    for (int k = 0; k < kmax; ++k) {
        if (blob_z_starts[k] > m_min_blob_zvtx) n_blobs++;
    }
    return n_blobs;
}

int CVUniverse::GetNNonVtxIsoBlobs() const {
    return GetInt("n_nonvtx_iso_blobs");
}

int CVUniverse::GetNNonVtxIsoBlobsAll() const {
    return GetInt("n_nonvtx_iso_blobs_all");
}

int CVUniverse::GetLeadingNonVtxIsoBlobPDG() const {
    return GetVecElem("nonvtx_iso_blobs_particle_pdg_in_prong",0);
}

int CVUniverse::GetLeadingNonVtxIsoBlobPrimaryPDG() const {
    return GetVecElem("nonvtx_iso_blobs_primary_particle_pdg_in_prong", 0);
}

int CVUniverse::GetTrueNBlobs() const {  // This is just messing around... -NHV 6/20/23
    int pi0_count = GetTrueNeutralPionCount();
    return pi0_count * 2.;
}

// ----------------------------------------------------------------------------
// ------------------------------ Neutron Stuff -------------------------------
// ----------------------------------------------------------------------------




int CVUniverse::GetNMADBlobs() const {
    return GetInt((MinervaUniverse::GetTreeName() + "_BlobIs3D_sz").c_str());
}

std::vector<ROOT::Math::XYZVector> CVUniverse::GetBlobsBegPos() const {
    std::vector<ROOT::Math::XYZVector> positions = {};
    if (GetInt((GetAnaToolName() + "_BlobBegX_sz").c_str()) == 0)
        return positions;
    std::vector<double> BlobBegX = GetVec<double>((GetAnaToolName() + "_BlobBegX").c_str());
    std::vector<double> BlobBegY = GetVec<double>((GetAnaToolName() + "_BlobBegY").c_str());
    std::vector<double> BlobBegZ = GetVec<double>((GetAnaToolName() + "_BlobBegZ").c_str());
    for (int i = 0; i < GetNMADBlobs(); i++) {
        ROOT::Math::XYZVector begpos(BlobBegX[i],BlobBegY[i],BlobBegZ[i]);
        positions.push_back(begpos);
    }
    return positions;
}

std::vector<ROOT::Math::XYZVector> CVUniverse::GetBlobsEndPos() const {
    std::vector<ROOT::Math::XYZVector> positions = {};
    if (GetInt((GetAnaToolName() + "_BlobEndX_sz").c_str()) == 0)
        return positions;
    std::vector<double> BlobBegX = GetVec<double>((GetAnaToolName() + "_BlobEndX").c_str());
    std::vector<double> BlobBegY = GetVec<double>((GetAnaToolName() + "_BlobEndY").c_str());
    std::vector<double> BlobBegZ = GetVec<double>((GetAnaToolName() + "_BlobEndZ").c_str());
    for (int i = 0; i < GetNMADBlobs(); i++) {
        ROOT::Math::XYZVector begpos(BlobBegX[i], BlobBegY[i], BlobBegZ[i]);
        positions.push_back(begpos);
    }
    return positions;
}

std::unique_ptr<NeutronMultiplicity::NeutEvent> CVUniverse::GetNeutEvent() const {
    ROOT::Math::XYZVector pmu(GetMuon4V().X(), GetMuon4V().Y(), GetMuon4V().Z());
    ROOT::Math::XYZVector vtx(GetVec<double>("vtx").at(0), GetVec<double>("vtx").at(1), GetVec<double>("vtx").at(2));
    if (GetNMADBlobs() == 0) {
        std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = std::make_unique<NeutronMultiplicity::NeutEvent>();
        return std::move(neutevent);
    }
    std::vector<ROOT::Math::XYZVector> blobbegpositions = GetBlobsBegPos();
    std::vector<ROOT::Math::XYZVector> blobendpositions = GetBlobsEndPos();
    if (!_is_neutron_config_set) {  // if the global config is not set
        std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = std::make_unique<NeutronMultiplicity::NeutEvent>(CVUniverse::GetNMADBlobs(),
                                                                                                                     vtx,
                                                                                                                     pmu,
                                                                                                                     CVUniverse::GetPrimaryProtonTrackEnd());  // default vals
        neutevent->SetReco(GetVec<int>((GetAnaToolName() + "_BlobID").c_str()),
                           GetVec<int>((GetAnaToolName() + "_BlobIs3D").c_str()),
                           GetVec<int>((GetAnaToolName() + "_Blob2DView").c_str()),
                           GetVec<double>((GetAnaToolName() + "_BlobTotalE").c_str()),
                           GetVec<double>((GetAnaToolName() + "_BlobClusterMaxE").c_str()),
                           blobbegpositions, blobendpositions);
        return std::move(neutevent);
    }  // else, if the global config is set without setting global neut event
    std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = std::make_unique<NeutronMultiplicity::NeutEvent>(CVUniverse::m_neutron_config,
                                                                                                                 CVUniverse::GetNMADBlobs(),
                                                                                                                 vtx,
                                                                                                                 pmu,
                                                                                                                 CVUniverse::GetPrimaryProtonTrackEnd());
    neutevent->SetReco(GetVec<int>((GetAnaToolName() + "_BlobID").c_str()),
                       GetVec<int>((GetAnaToolName() + "_BlobIs3D").c_str()),
                       GetVec<int>((GetAnaToolName() + "_Blob2DView").c_str()),
                       GetVec<double>((GetAnaToolName() + "_BlobTotalE").c_str()),
                       GetVec<double>((GetAnaToolName() + "_BlobClusterMaxE").c_str()),
                       blobbegpositions, blobendpositions);
    return std::move(neutevent);
}

std::unique_ptr<NeutronMultiplicity::NeutEvent> CVUniverse::GetTruthNeutEvent() const {
    std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetNeutEvent();
    if (GetNMADBlobs() == 0) {
        neutevent->SetTruth(std::vector<int>(), std::vector<int>(), std::vector<double>(), std::vector<double>(), std::vector<double>());
        return std::move(neutevent);
    }
    neutevent->SetTruth(GetVec<int>((GetAnaToolName() + "_BlobMCPID").c_str()),
                        GetVec<int>((GetAnaToolName() + "_BlobTopMCPID").c_str()),
                        GetVec<double>((GetAnaToolName() + "_BlobMCTopTrackPx").c_str()),
                        GetVec<double>((GetAnaToolName() + "_BlobMCTopTrackPy").c_str()),
                        GetVec<double>((GetAnaToolName() + "_BlobMCTopTrackPz").c_str()));
    return std::move(neutevent);
}

// Gives you the number of blobs selected as neutron candidates
int CVUniverse::GetNNeutCands() const {
    if (GetNMADBlobs() == 0) return 0;
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetNeutEvent();
    // return neutevent->GetNNeutCands();
    return m_neutevent->GetNNeutCands();
}

// Gives you the number of blobs that come from true neutrons
int CVUniverse::GetTrueNNeutCands() const {
    if (GetNMADBlobs() == 0) return 0;
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetTruthNeutEvent();
    // // std::cout << "True NNeutCands " << neutevent->GetTrueNeutCands().size() << std::endl;
    // return neutevent->GetNTrueNeutCands();
    return m_neutevent->GetNTrueNeutCands();
}

int CVUniverse::GetAllBlobCandsNeut() const {
    if (GetNMADBlobs() == 0) return 1;
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetNeutEvent();
    for (int i = 0; i < GetNMADBlobs(); i++) {
        // if (!neutevent->GetCandIsNeut(i)) return 0;
        if (!m_neutevent->GetCandIsNeut(i)) return 0;
    }
    return 1;
}

void CVUniverse::PrintMADBlobs() const {
    if (GetNMADBlobs() != 0) {
        // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetTruthNeutEvent();
        // std::cout << "from cand      : ";
        // int ncands = neutevent->GetNCands();
        // for (int i = 0; i < ncands; i++)
        //     std::cout << "\t(" << neutevent->GetCand(i)->GetCandBlobID() << ") " << neutevent->GetCand(i)->GetCandRecoEDep();
        // std::cout << std::endl;
        // std::cout << "raw order      : ";
        // for (int i = 0; i < GetInt((GetAnaToolName() + "_BlobID_sz").c_str()); i++) {
        //     // std::cout << totalE_order[i] << GetVec<double>((GetAnaToolName() + "_BlobTotalE").c_str()).at(i);
        //     int blobid = GetVec<int>((GetAnaToolName() + "_BlobID").c_str()).at(i);
        //     std::cout << "\t(" << blobid << ") "
        //               << GetVec<double>((GetAnaToolName() + "_BlobTotalE").c_str()).at(i);
        // }
        // std::cout << "\n" << std::endl;

        if (m_neutevent->GetNNeutCands() > 0) {
            std::cout << "\tvtx:        " << "\t" << GetVec<double>("vtx").at(0) << "\t" << GetVec<double>("vtx").at(1) << "\t" << GetVec<double>("vtx").at(2) << std::endl;
            std::cout << "\tblobbegpos: " << "\t" << m_neutevent->GetNeutCand(0)->m_begposition.X() << "\t" << m_neutevent->GetNeutCand(0)->m_begposition.Y() << "\t" << m_neutevent->GetNeutCand(0)->m_begposition.Z() << std::endl;
        }

        // std::vector<std::unique_ptr<NeutronMultiplicity::NeutCand>>& cands = CVUniverse::GetNeutEvent()->GetNeutCands();
        // // std::cout << "PID            : ";
        // bool nl = false;
        // for (int i = 0; i < cands.size(); i++) {
        //     int toppid = GetPlotNeutCandTopMCPID(i);
        //     if (toppid == 10) {  // other pid
        //         std::cout << "\ttoppid: " << cands[i]->m_blobID << " " << cands[i]->GetCandTruthTopPID() << " " << cands[i]->GetCandRecoEDep();
        //         nl = true;
        //     }
        //     if (toppid == 9) {  // pid of 0, no genie parent
        //         std::cout << "\tgeantparent: " << cands[i]->m_blobID << " " << cands[i]->GetCandTruthPID() << " " << cands[i]->GetCandRecoEDep();
        //         nl = true;
        //     }
        // }
        // if (nl) std::cout << "\n"
        //                   << std::endl;
    }
}


// TODO: Still need calo correction on this.
double CVUniverse::GetTotNeutBlobEGeV() const {
    double edep = 0.0;
    if (GetNMADBlobs() == 0) {
        // std::cout << edep << std::endl;
        return edep;
    }
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetNeutEvent();
    // int nneutcands = neutevent->GetNNeutCands();
    int nneutcands = m_neutevent->GetNNeutCands();
    for (unsigned int i = 0; i < nneutcands; i++) {
        // if (i == 2)
        // if (i == m_maxNCands_neutron) break;  // defaults to 9999
        // edep += neutevent->GetNeutCand(i)->GetCandRecoEDep();
        edep += m_neutevent->GetNeutCand(i)->GetCandRecoEDep();
    }
    // neutevent.reset();
    return edep * MeVGeV;
}


double CVUniverse::GetTrueTotNeutBlobEGeV() const {
    double edep = 0.0;
    if (GetNMADBlobs() == 0) {
        return edep;
    }
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetTruthNeutEvent();
    // int ntrueneutcands = neutevent->GetNTrueNeutCands();
    int ntrueneutcands = m_neutevent->GetNTrueNeutCands();
    if (ntrueneutcands == 0) return 0.0;
    for (unsigned int i = 0; i < ntrueneutcands; i++){
        // edep += neutevent->GetTrueNeutCand(i)->GetCandRecoEDep();
        edep += m_neutevent->GetTrueNeutCand(i)->GetCandRecoEDep();
    }
    return edep * MeVGeV;
}

int CVUniverse::GetPlotNeutCandMCPID() const {
    if (GetNMADBlobs() < 1) {
        return -9999;
    }
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetTruthNeutEvent();
    // int nneutcands = neutevent->GetNNeutCands();
    int nneutcands = m_neutevent->GetNNeutCands();
    if (nneutcands < 1)
        return -9999;
    // int pid = neutevent->GetNeutCand(0)->GetCandTruthPID();
    int pid = m_neutevent->GetNeutCand(0)->GetCandTruthPID();
    // if (pid == 0 || pid == -1) // is zero for blobs with no genie parent?
    if (pid == -1)
        return -9999;
    if (pid == 2112)          // neutron
        return 1;  
    else if (pid == 2212)     // proton
        return 2; 
    else if (pid == 111)      // pi0
        return 3; 
    else if (pid == 211)      // pi+
        return 4; 
    else if (pid == -211)     // pi-
        return 5;  
    else if (pid == 22)       // photon
        return 6;  
    else if (abs(pid) == 11)  // electron
        return 7; 
    else if (abs(pid) == 13)  // muon
        return 8; 
    else {
        // std::cout << "other pid = " << pid << std::endl;
        return 10;
    }
}

double CVUniverse::GetRemovalEnergyEfficiency() const {
    if (GetNMADBlobs() == 0)
        return 1.0;
    
    int ncands = m_neutevent->GetNCands();
    if (ncands == 0 )
        return 1.0;
    int ntrueneutcands = m_neutevent->GetNTrueNeutCands();
    if (ntrueneutcands == 0) {
        
    }
}

// This is GENIE parent of all blobs
int CVUniverse::GetPlotBlobCandTopMCPID(int index) const {
    if (GetNMADBlobs() < index + 1) {
        return -9999;
    }
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetTruthNeutEvent();
    // int nneutcands = neutevent->GetNNeutCands();
    int ncands = m_neutevent->GetNCands();
    if (ncands < index + 1)
        return -9999;
    // int pid = neutevent->GetNeutCand(index)->GetCandTruthTopPID();
    int pid = m_neutevent->GetCand(index)->GetCandTruthTopPID();
    // std::cout << "pid      for cand " << index << "\t" << pid << "\n";

    // if (pid == 0 || pid == -1) // is zero for blobs with no genie parent?
    if (pid == -1)
        return -9999;
    if (pid == 2112)  // neutron
        return 1;
    else if (pid == 2212)  // proton
        return 2;
    else if (pid == 111)  // pi0
        return 3;
    else if (pid == 211)  // pi+
        return 4;
    else if (pid == -211)  // pi-
        return 5;
    else if (pid == 22)  // photon
        return 6;
    else if (abs(pid) == 11)  // electron
        return 7;
    else if (abs(pid) == 13)  // muon
        return 8;
    else if (pid == 0)  // no genie parent
        return 9;
    else {
        // std::cout << "other pid = " << pid << std::endl;
        return 10;
    }
}

int CVUniverse::GetPlotNeutCandTopMCPID(int index) const {
    if (GetNMADBlobs() < index + 1) {
        return -9999;
    }
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetTruthNeutEvent();
    // int nneutcands = neutevent->GetNNeutCands();
    int nneutcands = m_neutevent->GetNNeutCands();
    if (nneutcands < index + 1)
        return -9999;
    // int pid = neutevent->GetNeutCand(index)->GetCandTruthTopPID();
    int pid = m_neutevent->GetNeutCand(index)->GetCandTruthTopPID();
    // std::cout << "pid      for cand " << index << "\t" << pid << "\n";

    // if (pid == 0 || pid == -1) // is zero for blobs with no genie parent?
    if (pid == -1)
        return -9999;
    if (pid == 2112)  // neutron
        return 1;
    else if (pid == 2212)  // proton
        return 2;
    else if (pid == 111)  // pi0
        return 3;
    else if (pid == 211)  // pi+
        return 4;
    else if (pid == -211)  // pi-
        return 5;
    else if (pid == 22)  // photon
        return 6;
    else if (abs(pid) == 11)  // electron
        return 7;
    else if (abs(pid) == 13)  // muon
        return 8;
    else if (pid == 0)  // no genie parent
        return 9;
    else {
        // std::cout << "other pid = " << pid << std::endl;
        return 10;
    }
}

int CVUniverse::GetPlotLeadingNeutCandTopMCPID() const {
    return GetPlotNeutCandTopMCPID(0);
}

int CVUniverse::GetPlotSecNeutCandTopMCPID() const {
    return GetPlotNeutCandTopMCPID(1);
}

int CVUniverse::GetPlotThirdNeutCandTopMCPID() const {
    return GetPlotNeutCandTopMCPID(2);
}

int CVUniverse::GetNeutCandNClusters(int index) const {
    if (m_neutevent->GetNNeutCands() < index + 1)
        return -99999.;
    const std::unique_ptr<NeutronMultiplicity::NeutCand>& cand = m_neutevent->GetNeutCand(index);
    return cand->GetCandNClusters();
}

int CVUniverse::GetNeutCandNHIClusters(int index) const {
    if (m_neutevent->GetNNeutCands() < index + 1)
        return -99999.;
    const std::unique_ptr<NeutronMultiplicity::NeutCand>& cand = m_neutevent->GetNeutCand(index);
    return cand->GetCandNHIClusters();
}

double CVUniverse::GetNeutCandvtxZDist(int index) const {
    if (CVUniverse::GetNMADBlobs() < index + 1)
        return -99999.;
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetNeutEvent();
    // if (neutevent->GetNNeutCands() < index + 1)
    if (m_neutevent->GetNNeutCands() < index + 1)
        return -99999.;
    // const std::unique_ptr<NeutronMultiplicity::NeutCand>& cand = neutevent->GetNeutCand(index);
    const std::unique_ptr<NeutronMultiplicity::NeutCand>& cand = m_neutevent->GetNeutCand(index);
    // return abs(cand->GetCandFlightPath().Z());
    return abs(cand->GetCandVtxZDist());
}

double CVUniverse::GetLeadingNeutCandvtxZDist() const {
    return GetNeutCandvtxZDist(0);
}
double CVUniverse::GetSecNeutCandvtxZDist() const {
    return GetNeutCandvtxZDist(1);
}
double CVUniverse::GetThirdNeutCandvtxZDist() const {
    return GetNeutCandvtxZDist(2);
}

double CVUniverse::GetNeutCandvtxTDist(int index) const {
    if (CVUniverse::GetNMADBlobs() < index + 1)
        return -99999.;
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetNeutEvent();
    if (m_neutevent->GetNNeutCands() < index + 1)
        return -99999.;
    const std::unique_ptr<NeutronMultiplicity::NeutCand>& cand = m_neutevent->GetNeutCand(index);
    // return abs(cand->GetCandFlightPath().Rho());
    return abs(cand->GetCandVtxTDist());
}

double CVUniverse::GetLeadingNeutCandvtxTDist() const {
    return GetNeutCandvtxTDist(0);
}
double CVUniverse::GetSecNeutCandvtxTDist() const {
    return GetNeutCandvtxTDist(1);
}
double CVUniverse::GetThirdNeutCandvtxTDist() const {
    return GetNeutCandvtxTDist(2);
}

double CVUniverse::GetNeutCandvtxSphereDist(int index) const {
    if (CVUniverse::GetNMADBlobs() < index + 1)
        return -99999.;
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetNeutEvent();
    if (m_neutevent->GetNNeutCands() < index + 1)
        return -99999.;
    const std::unique_ptr<NeutronMultiplicity::NeutCand>& cand = m_neutevent->GetNeutCand(index);
    // return cand->GetCandFlightPath().R();
    // std::cout << "distance for cand " << index << "\t" << cand->GetCandVtxDist() << "\n";
    return cand->GetCandVtxDist();
}

double CVUniverse::GetLeadingNeutCandvtxSphereDist() const {
    return GetNeutCandvtxSphereDist(0);
}
double CVUniverse::GetSecNeutCandvtxSphereDist() const {
    return GetNeutCandvtxSphereDist(1);
}
double CVUniverse::GetThirdNeutCandvtxSphereDist() const {
    return GetNeutCandvtxSphereDist(2);
}

double CVUniverse::GetNeutCandvtxBoxDist(int index) const {
    if (CVUniverse::GetNMADBlobs() < index + 1)
        return -99999.;
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetNeutEvent();

    if (m_neutevent->GetNNeutCands() < index + 1)
        return -99999.;
    const std::unique_ptr<NeutronMultiplicity::NeutCand>& cand = m_neutevent->GetNeutCand(index);
    ROOT::Math::XYZVector fp = cand->GetCandFlightPath();
    return std::max(abs(fp.Z()), abs(fp.Rho()));
}

double CVUniverse::GetLeadingNeutCandvtxBoxDist() const {
    return GetNeutCandvtxBoxDist(0);
}
double CVUniverse::GetSecNeutCandvtxBoxDist() const {
    return GetNeutCandvtxBoxDist(1);
}
double CVUniverse::GetThirdNeutCandvtxBoxDist() const {
    return GetNeutCandvtxBoxDist(2);
}

double CVUniverse::GetNeutCandEdepMeV(int index) const {
    if (CVUniverse::GetNMADBlobs() < index + 1)
        return -99999.;
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetNeutEvent();
    if (m_neutevent->GetNNeutCands() < index + 1)
        return -99999.;
    const std::unique_ptr<NeutronMultiplicity::NeutCand>& cand = m_neutevent->GetNeutCand(index);
    // std::cout << "edep     for cand " << index << "\t" << cand->GetCandRecoEDep() << "\n";
    return cand->GetCandRecoEDep();
}

double CVUniverse::GetLeadingNeutCandEdepMeV() const {
    return GetNeutCandEdepMeV(0);
}
double CVUniverse::GetSecNeutCandEdepMeV() const {
    return GetNeutCandEdepMeV(1);
}
double CVUniverse::GetThirdNeutCandEdepMeV() const {
    return GetNeutCandEdepMeV(2);
}

double CVUniverse::GetNeutCandClusterMaxEMeV(int index) const {
    if (CVUniverse::GetNMADBlobs() < index + 1)
        return -99999.;
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetNeutEvent();
    if (m_neutevent->GetNNeutCands() < index + 1)
        return -99999.;
    const std::unique_ptr<NeutronMultiplicity::NeutCand>& cand = m_neutevent->GetNeutCand(index);
    return cand->GetCandMaxClusterE();
}

double CVUniverse::GetLeadingNeutCandClusterMaxEMeV() const {
    return GetNeutCandClusterMaxEMeV(0);
}
double CVUniverse::GetSecNeutCandClusterMaxEMeV() const {
    return GetNeutCandClusterMaxEMeV(1);
}
double CVUniverse::GetThirdNeutCandClusterMaxEMeV() const {
    return GetNeutCandClusterMaxEMeV(2);
}

double CVUniverse::GetNeutCandMuonDist(int index) const {
    if (CVUniverse::GetNMADBlobs() < index + 1)
        return -99999.;
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetNeutEvent();
    if (m_neutevent->GetNNeutCands() < index + 1)
        return -99999.;
    const std::unique_ptr<NeutronMultiplicity::NeutCand>& cand = m_neutevent->GetNeutCand(index);
    ROOT::Math::XYZVector pmu(GetMuon4V().X(), GetMuon4V().Y(), GetMuon4V().Z());
    ROOT::Math::XYZVector fp = cand->GetCandFlightPath();
    double angle = ROOT::Math::VectorUtil::Angle(pmu, fp);
    return abs(fp.R() * std::sin(angle));
}

double CVUniverse::GetLeadingNeutCandMuonDist() const {
    return GetNeutCandMuonDist(0);
}
double CVUniverse::GetSecNeutCandMuonDist() const {
    return GetNeutCandMuonDist(1);
}
double CVUniverse::GetThirdNeutCandMuonDist() const {
    return GetNeutCandMuonDist(2);
}

double CVUniverse::GetNeutCandMuonAngle(int index) const {
    if (CVUniverse::GetNMADBlobs() < index + 1)
        return -99999.;
    if (m_neutevent->GetNNeutCands() < index + 1)
        return -99999.;
    const std::unique_ptr<NeutronMultiplicity::NeutCand>& cand = m_neutevent->GetNeutCand(index);
    ROOT::Math::XYZVector pmu(GetMuon4V().X(), GetMuon4V().Y(), GetMuon4V().Z());
    ROOT::Math::XYZVector fp = cand->GetCandFlightPath();
    return ROOT::Math::VectorUtil::Angle(pmu, fp) * 180. / M_PI;
}

double CVUniverse::GetLeadingNeutCandMuonAngle() const {
    return GetNeutCandMuonAngle(0);
}
double CVUniverse::GetSecNeutCandMuonAngle() const {
    return GetNeutCandMuonAngle(1);
}
double CVUniverse::GetThirdNeutCandMuonAngle() const {
    return GetNeutCandMuonAngle(2);
}

double CVUniverse::GetNeutCandMuonCosTheta(int index) const {
    if (CVUniverse::GetNMADBlobs() < index + 1)
        return -99999.;
    if (m_neutevent->GetNNeutCands() < index + 1)
        return -99999.;
    const std::unique_ptr<NeutronMultiplicity::NeutCand>& cand = m_neutevent->GetNeutCand(index);
    ROOT::Math::XYZVector pmu(GetMuon4V().X(), GetMuon4V().Y(), GetMuon4V().Z());
    ROOT::Math::XYZVector fp = cand->GetCandFlightPath();
    // std::cout << "costheta for cand " << index << "\t" << std::cos(ROOT::Math::VectorUtil::Angle(pmu, fp)) << "\n";
    return std::cos(ROOT::Math::VectorUtil::Angle(pmu, fp));
}

double CVUniverse::GetLeadingNeutCandMuonCosTheta() const {
    return GetNeutCandMuonCosTheta(0);
}

double CVUniverse::GetSecNeutCandMuonCosTheta() const {
    return GetNeutCandMuonCosTheta(1);
}

double CVUniverse::GetThirdNeutCandMuonCosTheta() const {
    return GetNeutCandMuonCosTheta(2);
}

double CVUniverse::GetNeutCandTrackEndDist(int index) const {
    if (CVUniverse::GetNMADBlobs() < index + 1 || CVUniverse::GetMultiplicity() < 2)
        return -99999.;
    if (m_neutevent->GetNNeutCands() < index + 1)
        return -99999.;
    const std::unique_ptr<NeutronMultiplicity::NeutCand>& cand = m_neutevent->GetNeutCand(index);
    return cand->GetCandTrackFlightPath().R();
    // ROOT::Math::XYZVector trackend = GetPrimaryProtonTrackEnd();
    // if (cand->GetCandIs3D() == 1) {
    //     ROOT::Math::XYZVector cand_pos = cand->GetCandPosition();
    //     return (cand_pos - trackend).R();
    // } else {
    //     ROOT::Math::XYZVector candview_pos = cand->GetCandViewPosition();
    //     if (cand->GetCandView() == 1) {
    //         ROOT::Math::XYZVector tmp_candview_pos = ROOT::Math::XYZVector(candview_pos.X(), trackend.Y(), candview_pos.Z());
    //         return (tmp_candview_pos - trackend).R();
    //     } else {
    //         ROOT::Math::XYZVector candview_trackend(ROOT::Math::VectorUtil::RotateZ(trackend, NeutronMultiplicity::view_angles[cand->GetCandView()]));
    //         ROOT::Math::XYZVector tmp_candview_pos = ROOT::Math::XYZVector(candview_pos.X(), candview_trackend.Y(), candview_pos.Z());
    //         return (tmp_candview_pos - candview_trackend).R() ;
    //     }
    // }
    // return -99999.;
}

double CVUniverse::GetLeadingNeutCandTrackEndDist() const {
    return GetNeutCandTrackEndDist(0);
}

double CVUniverse::GetSecNeutCandTrackEndDist() const {
    return GetNeutCandTrackEndDist(1);
}

double CVUniverse::GetThirdNeutCandTrackEndDist() const {
    return GetNeutCandTrackEndDist(2);
}

double CVUniverse::GetNeutCandTrackEndZDist(int index) const {
    if (CVUniverse::GetNMADBlobs() < index + 1 || CVUniverse::GetMultiplicity() < 2)
        return -99999.;
    if (m_neutevent->GetNNeutCands() < index + 1)
        return -99999.;
    const std::unique_ptr<NeutronMultiplicity::NeutCand>& cand = m_neutevent->GetNeutCand(index);
    return cand->GetCandTrackFlightPath().Z();
}

double CVUniverse::GetLeadingNeutCandTrackEndZDist() const {
    return GetNeutCandTrackEndZDist(0);
}

double CVUniverse::GetSecNeutCandTrackEndZDist() const {
    return GetNeutCandTrackEndZDist(1);
}

double CVUniverse::GetThirdNeutCandTrackEndZDist() const {
    return GetNeutCandTrackEndZDist(2);
}

double CVUniverse::GetNeutCandTrackEndTDist(int index) const {
    if (CVUniverse::GetNMADBlobs() < index + 1 || CVUniverse::GetMultiplicity() < 2)
        return -99999.;
    if (m_neutevent->GetNNeutCands() < index + 1)
        return -99999.;
    const std::unique_ptr<NeutronMultiplicity::NeutCand>& cand = m_neutevent->GetNeutCand(index);
    return cand->GetCandTrackFlightPath().Rho();
}

double CVUniverse::GetLeadingNeutCandTrackEndTDist() const {
    return GetNeutCandTrackEndTDist(0);
}

double CVUniverse::GetSecNeutCandTrackEndTDist() const {
    return GetNeutCandTrackEndTDist(1);
}

double CVUniverse::GetThirdNeutCandTrackEndTDist() const {
    return GetNeutCandTrackEndTDist(2);
}

double CVUniverse::GetNeutCandAngleToParent(int index) const {
    if (CVUniverse::GetNMADBlobs() < index + 1)
        return -99999.;
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetTruthNeutEvent();
    if (m_neutevent->GetNNeutCands() < index + 1)
        return -99999.;
    const std::unique_ptr<NeutronMultiplicity::NeutCand>& cand = m_neutevent->GetNeutCand(index);
    return cand->GetCandTruthAngleFromParent();
}

double CVUniverse::GetLeadingNeutCandAngleToParent() const {
    return GetNeutCandAngleToParent(0);
}

double CVUniverse::GetSecondNeutCandAngleToParent() const {
    return GetNeutCandAngleToParent(1);
}

double CVUniverse::GetLeadingNeutCandCosThetaToParent() const {
    return std::cos(GetNeutCandAngleToParent(0) * M_PI / 180.);
}

double CVUniverse::GetNeutCandLength(int index) const {
    if (CVUniverse::GetNMADBlobs() < index + 1)
        return -99999.;
    // std::unique_ptr<NeutronMultiplicity::NeutEvent> neutevent = CVUniverse::GetNeutEvent();
    if (m_neutevent->GetNNeutCands() < index + 1)
        return -99999.;
    const std::unique_ptr<NeutronMultiplicity::NeutCand>& cand = m_neutevent->GetNeutCand(index);
    return cand->GetCandLength();
}

double CVUniverse::GetLeadingNeutCandLength() const {
    return GetNeutCandLength(0);
}

double CVUniverse::GetSecondNeutCandLength() const {
    return GetNeutCandLength(1);
}

// nonvtx_isoblobs PID (primary particle that produced the particle contributing most to blob energy i.e., the pi0, not the two gammas)
int CVUniverse::GetPlotLeadingIsoBlobsPrimaryMCPID() const {
    int kmax = GetInt("nonvtx_iso_blobs_start_position_z_in_prong_sz");
    std::vector<double> blob_z_starts = GetVecDouble("nonvtx_iso_blobs_start_position_z_in_prong");
    // counts blobs with zvertex greater than set value
    int i_blob = -1;
    for (int k = 0; k < kmax; ++k) {
        if (blob_z_starts[k] > m_min_blob_zvtx){
            i_blob = k;
            break;
        } 
    }
    if (i_blob < 0)
        return -9999;
    int pid = GetVecElem("nonvtx_iso_blobs_primary_particle_pdg_in_prong", i_blob);
    if (pid == 0)
        return -9999;
    if (pid == 2112)  // neutron
        return 1;
    else if (pid == 2212)  // proton
        return 2;
    else if (pid == 111)  // pi0
        return 3;
    else if (pid == 211)  // pi+
        return 4;
    else if (pid == -211)  // pi-
        return 5;
    else if (pid == 22)  // photon
        return 6;
    else if (abs(pid) == 11)  // electron
        return 7;
    else if (abs(pid) == 13)  // muon
        return 8;
    else
        return 10;
}

int CVUniverse::GetPlotSecondIsoBlobsPrimaryMCPID() const {
    // Check that there's enough blobs in the event
    if (GetInt("nonvtx_iso_blobs_primary_particle_pdg_in_prong_sz") < 2)
        return -9999;

    int kmax = GetInt("nonvtx_iso_blobs_start_position_z_in_prong_sz");
    std::vector<double> blob_z_starts = GetVecDouble("nonvtx_iso_blobs_start_position_z_in_prong");
    // counts blobs with zvertex greater than set value
    int i_blob = -1;
    int first = 0;
    for (int k = 0; k < kmax; ++k) {
        if (blob_z_starts[k] > m_min_blob_zvtx) {
            if (first==0) {
                first = 1;
                continue;
            }
            i_blob = k;
            break;
        }
    }
    if (i_blob < 0)
        return -9999;
    int pid = GetVecElem("nonvtx_iso_blobs_primary_particle_pdg_in_prong", i_blob);
    if (pid == 0)
        return -9999;
    if (pid == 2112)  // neutron
        return 1;
    else if (pid == 2212)  // proton
        return 2;
    else if (pid == 111)  // pi0
        return 3;
    else if (pid == 211)  // pi+
        return 4;
    else if (pid == -211)  // pi-
        return 5;
    else if (pid == 22)  // photon
        return 6;
    else if (abs(pid) == 11)  // electron
        return 7;
    else if (abs(pid) == 13)  // muon
        return 8;
    else
        return 10;
}

double CVUniverse::GetTrueNeutronEGeV() const {
    // Returns true energy of leading neutron in an event
    double neut_E = -9999.;
    int pdgsize = GetInt("mc_nFSPart");
    for (int i = 0; i < pdgsize; i++) {
        int pdg = GetVecElem("mc_FSPartPDG", i);
        double energy = GetVecElem("mc_FSPartE", i);  // hopefully this is in MeV
        if (pdg == 2112)
            return energy*MeVGeV;  // Skip neutrons
    }
    return neut_E;
}


// Pion Scores
double CVUniverse::GetPionScore() const {
    return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_pion_score").c_str());
}
double CVUniverse::GetPionScore1() const {
    return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_pion_score1").c_str());
}
double CVUniverse::GetPionScore2() const {
    return GetDouble(std::string(MinervaUniverse::GetTreeName() + "_pion_score2").c_str());
}


// Charged pions

// One charged pion and charged pion count and CCQE except 1+ charged pions
int CVUniverse::GetTruthHasSingleChargedPion() const {
    int genie_n_charged_pion = 0;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    // std::vector<double> mc_FSPartE = GetVecDouble("mc_FSPartE");
    int mc_nFSPart = GetInt("mc_nFSPart");

    for (int i = 0; i < mc_nFSPart; i++) {
        int pdg = mc_FSPartPDG[i];

        if (pdg == 111)
            return 0;  // Neutral pions
        else if (abs(pdg) == 211)
            genie_n_charged_pion++;
        // Intermediate check of charged pion count
        if (genie_n_charged_pion > 1) return 0;
    }

    if (genie_n_charged_pion == 1) return 1;
    return 0;  // i.e. if genie_n_charged_pion == 0
}

int CVUniverse::GetTrueChargedPionCount() const {
    int genie_n_charged_pion = 0;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");

    for (int i = 0; i < mc_nFSPart; i++) {
        if (abs(mc_FSPartPDG[i]) == 211) genie_n_charged_pion++;
    }

    return genie_n_charged_pion;
}

int CVUniverse::GetTruthHasSingleLambda() const {
    int genie_n_lambda = 0;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    // std::vector<double> mc_FSPartE = GetVecDouble("mc_FSPartE");
    int mc_nFSPart = GetInt("mc_nFSPart");

    for (int i = 0; i < mc_nFSPart; i++) {
        int pdg = mc_FSPartPDG[i];

        if (abs(pdg) == 3122)
            genie_n_lambda++;
        if (genie_n_lambda > 1) 
            return 0;
        // if (pdg == 111)
        //     return 0;  // Neutral pions
        // else if (abs(pdg) == 211)
        //     genie_n_charged_pion++;
        // // Intermediate check of charged pion count
        // if (genie_n_charged_pion > 1) return 0;
    }

    if (genie_n_lambda == 1) 
        return 1;
    return 0;  // i.e. if genie_n_charged_pion == 0
}

int CVUniverse::GetTruthCCQELikeExceptForChargedPions() const {
    if (CVUniverse::GetTruthNuPDG() != m_analysis_neutrino_pdg) return 0;
    if (CVUniverse::GetCurrent() != 1) return 0;
    int genie_n_muons = 0;
    int genie_n_antimuons = 0;
    int genie_n_chargedpions = 0;
    double protonKECut = m_proton_ke_cut;
    bool neutrinoMode = 0;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    std::vector<double> mc_FSPartE = GetVecDouble("mc_FSPartE");
    int mc_nFSPart = GetInt("mc_nFSPart");

    if (m_analysis_neutrino_pdg > 0) neutrinoMode = 1;

    for (int i = 0; i < mc_nFSPart; i++) {
        int pdg = mc_FSPartPDG[i];
        int abs_pdg = abs(pdg);
        double energy = mc_FSPartE[i];
        double KEp = energy - MinervaUnits::M_p;

        // implement 120 MeV KE cut, if needed
        // The photon energy cut is hard-coded at 10 MeV at present. We're happy to make it general, if the need arises !

        if (abs_pdg == 211)
            genie_n_chargedpions++;
        else if (pdg == 111)
            return 0;                // Neutral Pions            Neutral Pions
        else if (abs_pdg == 3112 ||  // Sigma- and Sigma~+      Strange Baryons
                 abs_pdg == 3122 ||  // Lambda0 and Lambda~0    Strange Baryons
                 abs_pdg == 3212 ||  // Sigma0 and Sigma~0      Strange Baryons
                 abs_pdg == 3222)
            return 0;  // Sigma+ and Sigma~-      Strange Baryons
        else if (energy > m_photon_energy_cut &&
                 pdg == 22)
            return 0;               // Photons > Energy Cut
        else if (pdg == 130 ||      // KL0                     Strange Mesons
                 pdg == 310 ||      // KS0                     Strange Mesons
                 abs_pdg == 311 ||  // K0 and K~0              Strange Mesons
                 abs_pdg == 313 ||  // K*(892)0 and K*(892)~0  Strange Mesons
                 abs_pdg == 321 ||  // K+ and K-               Strange Mesons
                 abs_pdg == 323)
            return 0;                // K*(892)+ and K*(892)-   Strange Mesons
        else if (abs_pdg == 4112 ||  // Sigma_c0 and Sigma_c~0   Charmed Baryons
                 abs_pdg == 4122 ||  // Lambda_c+ and Lambda_c~- Charmed Baryons
                 abs_pdg == 4212 ||  // Sigma_c+ and Sigma_c~-   Charmed Baryons
                 abs_pdg == 4222)
            return 0;               // Sigma_c++ and Sigma_c~-- Charmed Baryons
        else if (abs_pdg == 411 ||  // D+ and D-                Charned Mesons
                 abs_pdg == 421)
            return 0;  // D0 and D~0               Charmed Mesons
        else if (!neutrinoMode &&
                 pdg == 2212 &&
                 KEp > protonKECut)
            return 0;  // For antinus, no protons > cut-off KE
        else if (pdg == 13)
            genie_n_muons++;
        else if (pdg == -13)
            genie_n_antimuons++;
        // Intermediate muon counts check
        if (genie_n_muons + genie_n_antimuons > 1) return 0;
    }
    if ((neutrinoMode && genie_n_muons == 0) ||
        (!neutrinoMode && genie_n_antimuons == 0) ||
        (genie_n_chargedpions == 0))
        return 0;
    else
        return 1;
}


int CVUniverse::GetTruthHasSinglePositivePion() const {
    int genie_n_pos_pion = 0;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    // std::vector<double> mc_FSPartE = GetVecDouble("mc_FSPartE");
    int mc_nFSPart = GetInt("mc_nFSPart");

    for (int i = 0; i < mc_nFSPart; i++) {
        int pdg = mc_FSPartPDG[i];
        if (pdg == 111)
            return 0;  // Neutral pions
        if (pdg == -211)
            return 0;  // Negative pions
        if (pdg == 211)
            genie_n_pos_pion++;
        // Intermediate check of charged pion count
        if (genie_n_pos_pion > 1) return 0;
    }
    if (genie_n_pos_pion == 1) return 1;
    return 0;  // i.e. if genie_n_pos_pion == 0
}

int CVUniverse::GetTruePositivePionCount() const {
    int genie_n_pos_pion = 0;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");

    for (int i = 0; i < mc_nFSPart; i++)
        if (mc_FSPartPDG[i] == 211) genie_n_pos_pion++;

    return genie_n_pos_pion;
}

int CVUniverse::GetTruthHasSingleNegativePion() const {
    int genie_n_neg_pion = 0;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    // std::vector<double> mc_FSPartE = GetVecDouble("mc_FSPartE");
    int mc_nFSPart = GetInt("mc_nFSPart");

    for (int i = 0; i < mc_nFSPart; i++) {
        int pdg = mc_FSPartPDG[i];
        if (pdg == 111)
            return 0;  // Neutral pions
        if (pdg == 211)
            return 0;  // Positive pions
        if (pdg == -211)
            genie_n_neg_pion++;
        // Intermediate check of charged pion count
        if (genie_n_neg_pion > 1) return 0;
    }
    if (genie_n_neg_pion == 1) return 1;
    return 0;  // i.e. if genie_n_neg_pion == 0
}

int CVUniverse::GetTrueNegativePionCount() const {
    int genie_n_neg_pion = 0;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");

    for (int i = 0; i < mc_nFSPart; i++)
        if (mc_FSPartPDG[i] == -211) genie_n_neg_pion++;

    return genie_n_neg_pion;
}

double CVUniverse::GetTruePionAngle() const {
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");
    double rad_wrtb = -9999;
    for (int i = 0; i < mc_nFSPart; i++) {
        if (abs(mc_FSPartPDG[i]) != 211) continue;
        TVector3 p3pi(GetVecElem("mc_FSPartPx", i), GetVecElem("mc_FSPartPy", i), GetVecElem("mc_FSPartPz", i));
        p3pi.RotateX(MinervaUnits::numi_beam_angle_rad);
        rad_wrtb = abs(p3pi.Theta());
        break;
    }
    double angle = rad_wrtb * 180. / M_PI;
    return angle;
}

double CVUniverse::GetExtraTrackAngle() const {
    // This is only intended for a sideband with only one proton candidate that failed proton score cuts (ie is a pion)
    // This expects you to have a multiplicity of only 2, & a pionscore cut pass or protonscore cut fail
    return abs(GetPrimaryProtonAngle() * 180. / M_PI);
}

// Michel Electrons 
int CVUniverse::GetNMichel() const { return GetInt("has_michel_vertex_type_sz"); }
std::vector<int> CVUniverse::GetMichelVertexType() const { return GetVecInt("has_michel_vertex_type"); }

int CVUniverse::GetImprovedNMichel() const { return GetInt("improved_michel_match_vec_sz"); }
std::vector<int> CVUniverse::GetImprovedMichelMatch() const { return GetVecInt("improved_michel_match_vec"); }

int CVUniverse::GetFittedNMichel() const { return GetInt("FittedMichel_michel_fitPass_sz"); }
std::vector<int> CVUniverse::GetFittedMichelFitPass() const { return GetVecInt("FittedMichel_michel_fitPass"); }

int CVUniverse::GetTrueFittedNMichel() const {
    int ntruefittedmichels = 0;
    int nfittedmichels = GetFittedNMichel();
    for (int i = 0; i < nfittedmichels; i++) {
        double datafrac = GetVecElem("FittedMichel_michel_datafraction", i);
        int fitted = GetVecElem("FittedMichel_michel_fitPass", i);
        if (fitted == 0) continue;
        if (datafrac > 0.5) continue;
        ntruefittedmichels++;
    }
    return ntruefittedmichels;
}

int CVUniverse::GetHasMichelElectron() const {
    if (GetNMichel() > 0) return 1;
    return 0;
}

int CVUniverse::GetHasImprovedMichelElectron() const {
    if (GetImprovedNMichel() > 0) return 1;
    return 0;
}

int CVUniverse::GetTruthHasMichel() const { return GetInt("truth_reco_has_michel_electron"); }
int CVUniverse::GetTruthHasImprovedMichel() const { return GetInt("truth_improved_michel_electron"); }

// Neutral Pions
int CVUniverse::GetTruthHasSingleNeutralPion() const {
    int genie_n_neutral_pion = 0;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");

    for (int i = 0; i < mc_nFSPart; i++) {
        int pdg = mc_FSPartPDG[i];

        if (abs(pdg) == 211)
            return 0;  // Charged pions
        else if (pdg == 111)
            genie_n_neutral_pion++;
        // Intermediate check of neutral pion count
        if (genie_n_neutral_pion > 1) return 0;
    }
    // Check final neutral pion count
    if (genie_n_neutral_pion == 1) return 1;
    return 0;  // By process of elimination, if neutral pion count == 0
}

int CVUniverse::GetTrueNeutralPionCount() const {
    int genie_n_neutral_pion = 0;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");

    for (int i = 0; i < mc_nFSPart; i++) {
        if (mc_FSPartPDG[i] == 111) genie_n_neutral_pion++;
    }

    return genie_n_neutral_pion;
}

// Other particles
int CVUniverse::GetTrueNeutronCount() const {
    int genie_n_neutrons = 0;

    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");

    for (int i = 0; i < mc_nFSPart; i++) {
        int pdg = mc_FSPartPDG[i];
        if (pdg == 2112) genie_n_neutrons++;
    }

    return genie_n_neutrons;
}

int CVUniverse::GetTrueNegMuonCount() const {
    int genie_n_negmuons = 0;

    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");

    for (int i = 0; i < mc_nFSPart; i++) {
        int pdg = mc_FSPartPDG[i];
        if (pdg == 13) genie_n_negmuons++;
    }

    return genie_n_negmuons;
}

int CVUniverse::GetTrueGammaCount() const {
    int genie_n_gammas = 0;

    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");

    for (int i = 0; i < mc_nFSPart; i++) {
        int pdg = mc_FSPartPDG[i];
        if (pdg == 22) genie_n_gammas++;
    }

    return genie_n_gammas;
}

// Michel+Blobs and MultiPion
int CVUniverse::GetTruthHasMultiPion() const {
    int genie_n_pion = 0;
    int genie_er_n_eta = 0;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");

    for (int i = 0; i < mc_nFSPart; i++) {
        int pdg = mc_FSPartPDG[i];
        if (abs(pdg) == 211 ||
            pdg == 111) genie_n_pion++;
        if (genie_n_pion > 1) {
            // std::cout << "found multipion" << std::endl;
            return 1;  // End early if conditions met
        }
    }

    // Look for presence of Eta in mc_er_*... They typically decay into 2+ pions
    int nerpart = GetInt("mc_er_nPart");
    std::vector<int> erpartID = GetVecInt("mc_er_ID");
    std::vector<int> erpartstatus = GetVecInt("mc_er_status");
    for (int i = 0; i < nerpart; i++) {
        int status = erpartstatus[i];
        int id = erpartID[i];

        if (abs(status) == 14 && id == 221) {
            // std::cout << "found eta" << std::endl;
            return 1;  // If there is an Eta passes
        }
    }
    // std::cout << "did not find multipion" << std::endl;
    // If no eta and genie_n_pion < 2 then fails
    return 0;
}

int CVUniverse::GetTruePionCount() const {
    int genie_n_charged_pion = 0;
    int genie_n_neutral_pion = 0;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");

    for (int i = 0; i < mc_nFSPart; i++) {
        int pdg = mc_FSPartPDG[i];
        if (abs(pdg) == 211)
            genie_n_charged_pion++;
        else if (pdg == 111)
            genie_n_neutral_pion++;
    }

    return genie_n_neutral_pion + genie_n_charged_pion;
}

int CVUniverse::GetEventRecordTrueEtaCount() const {
    int genie_er_n_eta = 0;
    int nerpart = GetInt("mc_er_nPart");
    std::vector<int> erpartID = GetVecInt("mc_er_ID");
    std::vector<int> erpartstatus = GetVecInt("mc_er_status");

    for (int i = 0; i < nerpart; i++) {
        bool neutrinoMode = GetAnalysisNuPDG() > 0;
        int status = erpartstatus[i];
        int id = erpartID[i];

        if (abs(status) == 14 && id == 221) genie_er_n_eta++;
    }

    return genie_er_n_eta;
}

int CVUniverse::GetHasMichelOrNBlobs() const {
    if (GetInt("improved_michel_match_vec_sz") > 0 ||
        CVUniverse::GetNBlobs() > 1)
        return 1;
    else
        return 0;
}

double CVUniverse::GetChargedPionAngle() const {
    // Returns the leading pion angle, use as a cut assuming you will only have on charged pion candidate (but possibly a proton candidate too)
    double angle = -9999.;  // In degrees
    if (CVUniverse::GetMultiplicity() < 2)
        return angle;
    double tree_Q2 = GetQ2QEGeV();  // used to test proton score

    double prim_proton_score = GetPrimaryProtonScore();
    if (GetPassProtonScoreCut(prim_proton_score, tree_Q2) == 0)  // No pass on this means the primary proton candidate is a pion,
        return GetPrimaryProtonAngle() * 180. / M_PI;  // so get it's angle and return
    
    int n_sec_proton_scores = GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores_sz").c_str());
    if (n_sec_proton_scores == 0) 
        return angle;  // If no secondary candidates, just return value from the first one
    std::vector<double> sec_proton_scores = GetVecDouble(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores").c_str());
    for (int i = 0; i < sec_proton_scores.size(); i++) {
        if (GetPassProtonScoreCut(sec_proton_scores[i], tree_Q2) == 0) {
            angle = GetProtonAngle(i);
            // if (tmp_angle < -2* M_PI)  // if the protonangle fails, it returns -9999. also (as of 3/19/24)
            //     return tmp_angle;
            return angle * 180. / M_PI;  // Otherewise, angle is good, spit it out
        }
    }
    return angle;
}

double CVUniverse::GetCosMuonPionAngle() const {
    // For finding the 3D angle between the muon and pion candidate in an event
    double angle = -9999.;
    // First check if there's another track, if not, return default value
    if (CVUniverse::GetMultiplicity() < 2)
        return angle; 
    // TODO: are the angle wrt beam?
    double proton_p;
    double proton_px;
    double proton_py;
    double proton_pz;

    // Now check if the extra tracks are pions 
    double tree_Q2 = GetQ2QEGeV();  // used to test proton score
    // Check primary first
    double prim_proton_score = GetPrimaryProtonScore();
    if (GetPassProtonScoreCut(prim_proton_score, tree_Q2) == 0) {  // No pass on this means the primary proton candidate is a pion,
        proton_p = GetProtonP(0);
        proton_px = GetProtonPx(0);
        proton_py = GetProtonPy(0);
        proton_pz = GetProtonPz(0);
    } else {  // Now check other tracks
        int n_sec_proton_scores = GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores_sz").c_str());
        if (n_sec_proton_scores == 0)
            return angle;  // If no secondary candidates, just return value from the first one
        std::vector<double> sec_proton_scores = GetVecDouble(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores").c_str());
        bool found = false;
        for (int i = 0; i < sec_proton_scores.size(); i++) {
            if (GetPassProtonScoreCut(sec_proton_scores[i], tree_Q2) == 0) {
                proton_p = GetProtonP(i);
                proton_px = GetProtonPx(i);
                proton_py = GetProtonPy(i);
                proton_pz = GetProtonPz(i);
                found = true;
                break;
            }
        }
        if (!found) return angle;
    }

    double mutheta = GetThetamu(); 
    double muphi = GetPhimu();

    double muon_px = GetPmu()*std::sin(mutheta) * std::cos(muphi);
    double muon_py = GetPmu()*std::sin(mutheta) * std::sin(muphi);
    double muon_pz = GetPmu()*std::cos(mutheta);

    double cos_angle_mupi = (muon_px*proton_px + muon_py*proton_py+muon_pz*proton_pz)/(GetPmu()*proton_p);
    return cos_angle_mupi;
}

int CVUniverse::GetNPionTracks() const {
    int n_pions = 0;
    // Check that there are actually tracks to look at
    if (CVUniverse::GetMultiplicity() < 2)
        return n_pions;  // Since no non-muon tracks, there can't be any pions

    double tree_Q2 = GetQ2QEGeV();

    // First check primary proton candidates
    double prim_proton_score = GetPrimaryProtonScore1();
    int prim_is_proton = GetPassProtonScoreCut(prim_proton_score, tree_Q2);
    if (prim_is_proton == 0)
        n_pions += 1;  // if it fails, that's a pion, so add to count

    // Next check secondary proton candidates
    int n_sec_proton_scores = GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores_sz").c_str());
    if (n_sec_proton_scores == 0)
        return n_pions;  // If no secondary candidates, just return value from the first one

    std::vector<double> sec_proton_scores = GetVecDouble(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores").c_str());
    for (auto score : sec_proton_scores) {  // Loop over the scores
        if (GetPassProtonScoreCut(score, tree_Q2) == 0)
            n_pions += 1; // If that doesn't pass the score cut, then it's a pion so add to count
    }

    return n_pions;  // Return how many pions there are
}

int CVUniverse::GetNProtonPionTracks() const {
    int n_part = 0;
    if (CVUniverse::GetPrimaryProtonScore() < 0) return 0;
    n_part+=1;
    n_part += GetInt(std::string(MinervaUniverse::GetTreeName() + "_sec_protons_proton_scores_sz").c_str());
    return n_part;
}

int CVUniverse::GetHasMultiPion() const {
    // This finds out if there are
    //  1. more than one charged pion signatures (ie 2 or more non-proton non-muon tracks)
    //  2. at least one charged pion signature AND one neutral pion signautre
    // To be used for the multipi sideband (for antinu) as a reconstruction cut
    // The blob sideband allows for N_blobs>=2, so we don't worry about the multi neutral pion case for this one

    int n_pion_tracks = CVUniverse::GetNPionTracks();  // This counts how many tracks pass pion score
    if (n_pion_tracks == 0) return 0; // if no pion tracks, return false
    if (n_pion_tracks >= 2) return 1; // if 2 or more pion tracks, return true

    // Anything that makes it here has one pion track, check to see if there's any pi0 signatures
    int n_blobs = CVUniverse::GetNBlobs();
    if (n_blobs >= 2) return 1;
    // else
    return 0;
}

// Other particles

int CVUniverse::GetTrueNumberOfFSParticles() const {
    return GetInt("mc_nFSPart");
}

int CVUniverse::GetTrueLightMesonCount() const {  // Just base etas right now
    int genie_n_light_meson = 0;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");
    for (int i = 0; i < mc_nFSPart; i++) {
        if (mc_FSPartPDG[i] == 221) genie_n_light_meson++;
    }
    return genie_n_light_meson;
}

int CVUniverse::GetTrueCharmedMesonCount() const {  // D_+ and D_0
    int genie_n_charmed_meson = 0;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");
    for (int i = 0; i < mc_nFSPart; i++) {
        if (mc_FSPartPDG[i] == 411 ||
            mc_FSPartPDG[i] == 421) genie_n_charmed_meson++;
    }
    return genie_n_charmed_meson;
}

int CVUniverse::GetTrueStrangeMesonCount() const {  // K__L0, K_S0, K_0, K_*(892)0, K_+, K_*(892)+
    int genie_n_strange_meson = 0;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");
    for (int i = 0; i < mc_nFSPart; i++) {
        if (mc_FSPartPDG[i] == 130 ||
            mc_FSPartPDG[i] == 310 ||
            mc_FSPartPDG[i] == 311 ||
            mc_FSPartPDG[i] == 313 ||
            abs(mc_FSPartPDG[i]) == 321 ||
            abs(mc_FSPartPDG[i]) == 323) genie_n_strange_meson++;
    }
    return genie_n_strange_meson;
}

int CVUniverse::GetTrueCharmedBaryonCount() const {  // Sigma_c0, Lambda_c+, Sigma_c+, Sigma_c++
    int genie_n_charmed_baryon = 0;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");
    for (int i = 0; i < mc_nFSPart; i++) {
        if (mc_FSPartPDG[i] == 4112 ||
            mc_FSPartPDG[i] == 4122 ||
            mc_FSPartPDG[i] == 4212 ||
            mc_FSPartPDG[i] == 4222) genie_n_charmed_baryon++;
    }
    return genie_n_charmed_baryon;
}

int CVUniverse::GetTrueStrangeBaryonCount() const {  // Sigma_-, Lambda, Sigma_0, Sigma_+
    int genie_n_strange_baryon = 0;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");
    for (int i = 0; i < mc_nFSPart; i++) {
        if (mc_FSPartPDG[i] == 3112 ||
            mc_FSPartPDG[i] == 3122 ||
            mc_FSPartPDG[i] == 3212 ||
            mc_FSPartPDG[i] == 3222) genie_n_strange_baryon++;
    }
    return genie_n_strange_baryon;
}

std::map<int, int> CVUniverse::GetTrueFSCountsPerPDG() const {
    std::map<int, int> true_counts_per_pdg;
    std::vector<int> mc_FSPartPDG = GetVecInt("mc_FSPartPDG");
    int mc_nFSPart = GetInt("mc_nFSPart");
    for (int i = 0; i < mc_nFSPart; i++) {
        if (true_counts_per_pdg.count(mc_FSPartPDG[i]))
            true_counts_per_pdg[i]++;
        else
            true_counts_per_pdg[mc_FSPartPDG[i]] = 1;
    }

    std::vector<int> common_pdgs = {211, -211, 111, 2212, 2112, 13, 22};
    for (auto pdg : common_pdgs) {
        if (!true_counts_per_pdg.count(pdg)) true_counts_per_pdg[pdg] = 0;
    }

    return true_counts_per_pdg;
}

int CVUniverse::GetMCTargetA() const { return GetInt("mc_targetA"); }
int CVUniverse::GetMCTargetZ() const { return GetInt("mc_targetZ"); }
int CVUniverse::GetMCTargetNucleon() const { return GetInt("mc_targetNucleon"); }

int CVUniverse::Dummy() const { return 0; }

// Arachne

void CVUniverse::PrintTrueArachneLink() const {
    int link_size = 200;
    char link[link_size];
    int run = GetInt("mc_run");
    int subrun = GetInt("mc_subrun");
    int gate = GetInt("mc_nthEvtInFile") + 1;
    int slice = GetVecElem("slice_numbers", 0);
    snprintf(link,link_size,
            "https://minerva05.fnal.gov/Arachne/"
            "arachne.html\?det=SIM_minerva&recoVer=v21r1p1&run=%d&subrun=%d&gate="
            "%d&slice=%d",
            run, subrun, gate, slice);
    std::cout << link << std::endl;
    /*std::cout << "Lepton E: " <<  GetElepTrueGeV() << " Run " << run << "/"<<subrun << "/" << gate << "/" << slice << std::endl;
    std::cout << "Printing Available Energy " << NewEavail() << std::endl;
    std::cout << "Muon P: " << GetMuonP() << std::endl;
    std::cout << "Get Muon Pt: " << GetMuonPT() << std::endl;
    std::cout << "Get Muon Pz: " << GetMuonPz() << std::endl;
    std::cout << "Get Muon PT True " << GetMuonPTTrue() << std::endl;*/
}

std::string CVUniverse::StringTrueArachneLink() const {
    int link_size = 200;
    char link[link_size];
    int run = GetInt("mc_run");
    int subrun = GetInt("mc_subrun");
    int gate = GetInt("mc_nthEvtInFile") + 1;
    int slice = GetVecElem("slice_numbers", 0);
    snprintf(link, link_size,
            "https://minerva05.fnal.gov/Arachne/"
            "arachne.html\?det=SIM_minerva&recoVer=v21r1p1&run=%d&subrun=%d&gate="
            "%d&slice=%d",
            run, subrun, gate, slice);
    return link;
}

void CVUniverse::PrintDataArachneLink() const {
    int link_size = 200;
    char link[link_size];
    int run = GetInt("ev_run");
    int subrun = GetInt("ev_subrun");
    int gate = GetInt("ev_gate");
    int slice = GetVecElem("slice_numbers", 0);
    snprintf(link, link_size,
            "https://minerva05.fnal.gov/Arachne/"
            "arachne.html\?det=MV&recoVer=v21r1p1&run=%d&subrun=%d&gate="
            "%d&slice=%d",
            run, subrun, gate, slice);
    std::cout << link << std::endl;
    // std::cout << "Lepton E: " <<  GetMuonPT() << " Run " << run << "/"<<subrun << "/" << gate << "/" << slice << std::endl;
}

std::string CVUniverse::StringDataArachneLink() const {
    int link_size = 200;
    char link[link_size];
    int run = GetInt("ev_run");
    int subrun = GetInt("ev_subrun");
    int gate = GetInt("ev_gate");
    int slice = GetVecElem("slice_numbers", 0);
    snprintf(link, link_size,
            "https://minerva05.fnal.gov/Arachne/"
            "arachne.html\?det=MV&recoVer=v21r1p1&run=%d&subrun=%d&gate="
            "%d&slice=%d",
            run, subrun, gate, slice);
    return link;
}

void CVUniverse::Print() const {
    std::cout
        << ShortName() << ", "
        << GetRun() << ", "
        << GetSubRun() << ", "
        << GetGate() << ", "
        << GetTruthNuPDG() << ","
        << GetTruthIsCC() << ","
        << GetTruthIsCCQELike() << ", "
        // << GetIsMinosMatchTrack() << ", "
        << CVUniverse::GetRecoilEnergyGeV() << ", "
        << CVUniverse::GetTrueEAvailGeV() << ", "
        << std::endl;
}

#endif