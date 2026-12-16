#define HYPERDIMAND1D2D
int main(const int argc, const char *argv[]) {
    gROOT->ProcessLine("gErrorIgnoreLevel = kWarning;");
    //+++++++++++++++++++++++++++++  Initialization +++++++++++++++++++++++++++++
    std::string in_configfilename;
    if (argc > 1) {
        in_configfilename = std::string(argv[1]);
    } else {
        std::cout << " arguments are:\n loop <config> [<prescale from config file>] " << std::endl;
        exit(0);
    }
    std::string configfilename = in_configfilename.find(".json") != std::string::npos ? in_configfilename : in_configfilename + ".json";
    // std::string configfilename(in_configfilename + ".json");
    NuConfig config;
    config.Read(configfilename);
    std::string top = config.ToString(); // used later for printing out, moved up here to trip any unset environ errors to avoid crashes at the end of the loop

    if (argc > 2) {
        prescale = std::stoi(argv[2]);
    } else {
        prescale = config.GetDouble("prescale");
    }
    std::string dir = "";
    if (argc > 3) dir = std::string(argv[3]);
    // bool LOCAL = config.GetBool("local");
    // double kecut = config.GetDouble("protonKECutMeV");
    int pdg = config.GetInt("pdg");
    bool neutrinomode = (pdg > 0);
    int version = 1;
    if (config.IsMember("version")) {
        version = config.GetInt("version");
    }

    bool closure = false;
    if (config.IsMember("closure")) {
        closure = config.GetBool("closure");
    }

    std::string tunedmc = "untuned";  // can be set to "both", "tuned", or "untuned"
    if (config.IsMember("tunedmc")) {
        tunedmc = config.GetString("tunedmc");
        std::cout << "runsamplesMain: \'tunedmc\' configured in main config and set to " << tunedmc << std::endl;
    }
    if (config.IsMember("scalefileIn")) {  // check if you have a scalefile specified
        if (config.GetString("scalefileIn") == "") {
            tunedmc = "untuned";
            std::cout << "runsamplesMain: WARNING: no \'scalefileIn\' specficied. Defaulting \'tunedmc\' to \'untuned\'." << std::endl;
        }
    } else {
        tunedmc = "untuned";
        std::cout << "runsamplesMain: WARNING: \'scalefileIn\' not found in main config. Defaulting \'tunedmc\' to \'untuned\'." << std::endl;
    }

    // Deprecated but should be backwards compatible
    bool useTuned;
    if (config.IsMember("useTuned")) {
        useTuned = config.GetBool("useTuned");
        std::cout << "runsamplesMain: WARNING: useTuned deprecated. Use tunedmc instead. Setting tunedmc accordingly" << std::endl;
        useTuned == false ? tunedmc = "untuned" : tunedmc = "both";
    }

    bool doresolution = false;
    if (config.IsMember("DoResolution")) {
        doresolution = config.GetBool("DoResolution");
        std::cout << " ask for resolutions" << std::endl;
    }

    bool dotypes = false;
    if (config.IsMember("DoTypes")) {
        dotypes = config.GetBool("DoTypes");
    }
    if (dotypes)
        std::cout << " Will fill MC int types for all variables" << std::endl;

    bool dostatusbar = false;
    if (config.IsMember("statusbar"))
        dostatusbar = config.GetBool("statusbar");
    if (dostatusbar)
        std::cout << " Will print out status bar. Not recommended for grid jobs..." << std::endl;

    bool doextended2p2h = false;
    if (config.IsMember("DoExtended2p2h")) {
        doextended2p2h = config.GetBool("DoExtended2p2h");
        std::cout << " Will do extended 2p2h. I will remove unphysical events... " << std::endl;
    }
    //===========================================================================
    // MacroUtil (makes your anatuple chains)
    //===========================================================================

    const std::string mc_file_list(config.GetString("mcIn"));
    std::string data_file_list;
    if (!closure) {
        data_file_list = config.GetString("dataIn");
    } else {
        data_file_list = mc_file_list;
    }

    const std::string plist_string(config.GetString("playlist"));
    // 2p2h files don't exist for 6H-J. This will break the code
    if (doextended2p2h) {
        std::vector<std::string> badplists = {"minervame6H", "minervame6I", "minervame6J"};
        if (find(badplists.begin(),badplists.end(), plist_string) != badplists.end()) {
            std::cout << "ERROR: Requested playlist that is not in extended 2p2h playlists. Exiting..." << std::endl;
            assert(0);
        }
    }


    const std::string reco_tree_name(config.GetString("recoName"));

    const std::string truth_tree_name("Truth");

    // const std::string background_tag = config.GetString("background");
    // const std::string signal_tag = config.GetString("signal");
    // const std::string data_tag = config.GetString("data");
    const bool do_truth = true;

    PlotUtils::MacroUtil util(reco_tree_name, mc_file_list, data_file_list,
                              plist_string, do_truth);

    // Data, MC reco, and Truth trees

    util.PrintMacroConfiguration("runEventLoop");

    // Setup systematics-related constants
    // TODO These should be handled by PU::MacroUtil

    // this is now obselete
    // PlotUtils::MinervaUniverse::SetNonResPiReweight(config.GetInt("NonResPiReweight"));
    // This is used in v4 only, and reduces some systematics somehow, set by ModelFromConfig
    // PlotUtils::MinervaUniverse::SetDeuteriumGeniePiTune(config.GetInt("DeuteriumGeniePiTune"));

    // this is new as of ~2024
    PlotUtils::MinervaUniverse::RPAMaterials(true);

    PlotUtils::MinervaUniverse::SetNuEConstraint(config.GetInt("NuEConstraint"));  // Needs to be on to match Dan's ME 2D inclusive analysis

    PlotUtils::MinervaUniverse::SetNFluxUniverses(config.GetInt("fluxUniverses"));

    PlotUtils::MinervaUniverse::SetPlaylist(plist_string);

    PlotUtils::MinervaUniverse::SetAnalysisNuPDG(pdg);

    // see docdb 28556 for description of these flags for the hadron interaction reweighter.
    PlotUtils::MinervaUniverse::SetReadoutVolume("Tracker");
    // Neutron CV reweight is on by default (recommended you keep this on)
    PlotUtils::MinervaUniverse::SetMHRWeightNeutronCVReweight(config.GetInt("Geant4NeutronCV"));
    // Elastics are on by default (recommended you keep this on)
    PlotUtils::MinervaUniverse::SetMHRWeightElastics(config.GetInt("Geant4Elastics"));
    PlotUtils::MinervaUniverse::SetTreeName(reco_tree_name);

    // PlotUtils::MinervaUniverse::SetZExpansionFaReweight(false);
    
    // if (config.IsMember("RPAMaterials")){
    //     PlotUtils::MinervaUniverse::RPAMaterials(config.GetInt("RPAMaterials"));
    // }

    //===========================================================================
    // Warper if you want to do warps
    //===========================================================================

    PlotUtils::weight_warper warper = weight_warper(config);
    // This is just a yes or no switch to turn on the warper. Set to warpedmc in main config to "warped", "both", or "custom" to make this true
    bool dowarp = warper.GetDoWarp();
    // This is the actual string to get you to mess with models specifically, rather than custom warps
    std::string warpedmc = warper.GetWarpedMCConfig();

    //===========================================================================
    // MODELS TODO: needs a driver
    //===========================================================================
    std::vector<std::unique_ptr<PlotUtils::Reweighter<CVUniverse, PlotUtils::detail::empty>>> MnvTune;
    NuConfig modeltuneConfig;

    if (config.IsMember("modeltuneFile")) {

        std::string modeltunefilename = config.GetString("modeltuneFile");
        if (warpedmc == "no2p2htune") {  // Skip this to do a weird warp
            std::size_t pos = modeltunefilename.find(".json");
            modeltunefilename.insert(pos, "_no2p2htune");
            std::cout << "runsamplesmain: warp set to no2p2htune, using the tune config" << modeltunefilename << std::endl;
        }
        std::cout << " using config for model tune " << modeltunefilename << std::endl;
        modeltuneConfig.Read(modeltunefilename);
        CCQENu::ModelFromConfig* modeltune = new CCQENu::ModelFromConfig(modeltuneConfig);
        // MnvTune = modeltune->GetModelTunesFromConfig();
        // There are some unphyscal events in the extended 2p2h samples. This will add a reweighter that sets their weights to zero.
        if (doextended2p2h) {
            modeltune->SetDoExtended2p2h(true);
        }
        std::vector<PlotUtils::Reweighter<CVUniverse, PlotUtils::detail::empty>*> tunevec = modeltune->GetModelTunesFromConfig();
        bool dozexpansion = modeltune->GetDoZExpansion() ? true : false;
        PlotUtils::MinervaUniverse::SetZExpansionFaReweight(dozexpansion);
        for (auto tune : tunevec) {
            MnvTune.emplace_back(tune);
        }
        std::cout << ">>>>>>>>>> MnvTune vec size is \t" << MnvTune.size() << std::endl;

    } else {
        PlotUtils::MinervaUniverse::SetZExpansionFaReweight(false);
        std::string modeltune = "MnvTunev1";
        if (config.IsMember("MinervaModel")) {  // TODO
            modeltune = config.GetString("MinervaModel");
            std::cout << "runsamplesMain: MinervaModel configured in main config and set to " << modeltune << std::endl;
        } else {
            std::cout << "runsamplesMain: MinervaModel NOT configured or set in main config. Defaulting to MnvTunev1." << std::endl;
            modeltune = "MnvTunev1";
        }

        std::string tunever = "";

        if (modeltune.find("MnvTunev") != std::string::npos)
            tunever = modeltune.erase(0, 8);
        std::vector<std::string> tunelist;
        size_t pos = 0;
        std::string token;
        while ((pos = tunever.find(".")) != std::string::npos) {
            token = tunever.substr(0, pos);
            tunelist.push_back(token);
            tunever.erase(0, pos + 1);
        }
        tunelist.push_back(tunever);
        while (tunelist.size() != 3) {
            tunelist.push_back("0");
        }
        std::cout << "MnvTune version: \t";
        for (auto i : tunelist) {
            std::cout << i << "\t";
        }
        std::cout << std::endl;

        // std::vector<std::unique_ptr<PlotUtils::Reweighter<CVUniverse, PlotUtils::detail::empty>>> MnvTune;
        // Baseline stuff
        if (tunelist[0] == "1" || tunelist[0] == "2" || tunelist[0] == "4") {
            MnvTune.emplace_back(new PlotUtils::FluxAndCVReweighter<CVUniverse, PlotUtils::detail::empty>());

            MnvTune.emplace_back(new PlotUtils::MINOSEfficiencyReweighter<CVUniverse, PlotUtils::detail::empty>());
            MnvTune.emplace_back(new PlotUtils::RPAReweighter<CVUniverse, PlotUtils::detail::empty>());

            bool NonResPiReweight = true;
            bool DeuteriumGeniePiTune = false;  // Deut should be 0? for v1?
            if (tunelist[0] == "4")
                DeuteriumGeniePiTune = true;  // Deut should be true? for v4?
            MnvTune.emplace_back(new PlotUtils::GENIEReweighter<CVUniverse, PlotUtils::detail::empty>(NonResPiReweight, DeuteriumGeniePiTune));

            if (warpedmc == "no2p2htune") {  // Skip this to do a weird warp
                std::cout << "weight_warper: warp set to no2p2htune, so turning that off WARNING: no longer using proper MnvTunev1 or v2" << std::endl;
            } else {
                MnvTune.emplace_back(new PlotUtils::LowRecoil2p2hReweighter<CVUniverse, PlotUtils::detail::empty>());
            }
        }
        // Low Q2 pion stuff
        if (tunelist[0] == "2" || tunelist[0] == "4") {
            std::string fittype;
            if (tunelist[0] == "2") fittype = "JOINT";
            if (tunelist[0] == "4") fittype = "MENU1PI";
            MnvTune.emplace_back(new PlotUtils::LowQ2PiReweighter<CVUniverse, PlotUtils::detail::empty>(fittype));
        }
        // Diffractive stuff
        if (tunelist[1] == "2") {
            MnvTune.emplace_back(new CCQENu::CoherentPiReweighter<CVUniverse, PlotUtils::detail::empty>);
            MnvTune.emplace_back(new CCQENu::DiffractiveReweighter<CVUniverse, PlotUtils::detail::empty>);
        }
    }
    std::cout << ">>>>>>>>>> MnvTune vec size is \t" << MnvTune.size() << std::endl;

    Model<CVUniverse, PlotUtils::detail::empty> model(std::move(MnvTune));
    if (PlotUtils::MinervaUniverse::UseDeuteriumGeniePiTune()) std::cout << " >>>>>>>>>>> MINERvAUniverse: UseDeuteriumGeniePiTune" << std::endl;
    //====================MC Reco tuning for bkg subtraction=====================
    // Initialize the rescale for tuning MC reco for background subtraction later

    PlotUtils::weight_MCreScale mcRescale = weight_MCreScale(config);
    tunedmc = mcRescale.m_tunedmc;

    //===========================================================================
    // Systematics
    // GetStandardSystematics in Systematics.h
    //===========================================================================

    std::map<std::string, std::vector<CVUniverse *>> mc_error_bands = systematics::GetStandardSystematics(util.m_mc, config);

    std::map<std::string, std::vector<CVUniverse *>> truth_error_bands = systematics::GetStandardSystematics(util.m_truth, config);

    std::cout << " mc error bands is " << mc_error_bands.size() << std::endl;
    std::cout << " truth error bands is " << truth_error_bands.size() << std::endl;

    // If we're doing data we need a single central value universe.
    // TODO Take care of this in PU::MacroUtil.
    CVUniverse *data_universe = new CVUniverse(util.m_data);
    std::vector<CVUniverse *> data_band = {data_universe};
    std::map<std::string, std::vector<CVUniverse *>> data_error_bands;

    data_error_bands["cv"] = data_band;

    NuConfig paramsConfig;
    // Selection Criteria
    if (config.IsMember("paramsFile")) {
        std::cout << " configuring cvuniverse parameters" << std::endl;
        std::string paramsfilename = config.GetString("paramsFile");
        paramsConfig.Read(paramsfilename);
        // Print applicable configurables?
        bool printConfigs = 1;
        if (paramsConfig.IsMember("printConfigs")) printConfigs = paramsConfig.GetBool("printConfigs");
        // Set applicable configurables
        if (paramsConfig.IsMember("MinimumBlobZVtx")) {
            CVUniverse::SetMinBlobZVtx(paramsConfig.GetConfig("MinimumBlobZVtx").GetDouble("min"), printConfigs);
        }
        if (paramsConfig.IsMember("PhotonEnergyCut")) {
            CVUniverse::SetPhotonEnergyCut(paramsConfig.GetConfig("PhotonEnergyCut").GetDouble("energy"), printConfigs);
        }
        if (paramsConfig.IsMember("ProtonScoreConfig")) {
            CVUniverse::SetProtonScoreConfig(paramsConfig.GetConfig("ProtonScoreConfig"), printConfigs);
        }
        if (paramsConfig.IsMember("ProtonKECut")) {
            CVUniverse::SetProtonKECut(paramsConfig.GetConfig("ProtonKECut").GetDouble("energy"), printConfigs);
        }

        std::cout << " checking neutron config " << std::endl;
        if (paramsConfig.IsMember("NeutronConfig")) {
            CVUniverse::SetNeutronConfig(paramsConfig.GetConfig("NeutronConfig"), printConfigs);
            std::cout << " finished setting neutron config " << std::endl;
        }
        std::cout << " setting recoil branch." << std::endl;

        if (paramsConfig.IsMember("RecoilBranchConfig")) {
            std::cout << " setting recoil branch." << std::endl;
            CVUniverse::SetRecoilBranch(paramsConfig.GetConfig("RecoilBranchConfig"), printConfigs);
            std::cout << " finished setting recoil branch." << std::endl;
        }
        CVUniverse::SetAnalysisNeutrinoPDG(pdg, printConfigs);
    }

    std::string cutsfilename = config.GetString("cutsFile");
    NuConfig cutsConfig;
    cutsConfig.Read(cutsfilename);
    std::string cuts = cutsConfig.ToString();  // used later for printing out, moved up here to trip any unset environ errors to avoid crashes at the end of the loop

    std::vector<std::string> categoriesToDo = {};
    bool catstodoset = false;
    if (config.IsMember("runcategories")) {
        categoriesToDo = config.GetStringVector("runcategories");
        if (categoriesToDo.size()!=0) catstodoset = true;
    }
    std::string samplesfilename = config.GetString("samplesFile");
    NuConfig samplesConfig;
    std::vector<string> samplesToDo = config.GetStringVector("runsamples");  // get the master list.
    samplesConfig.Read(samplesfilename);
    std::string sam = samplesConfig.ToString();  // used later for printing out, moved up here to trip any unset environ errors to avoid crashes at the end of the loop

    std::vector<CCQENu::Sample> samples;

    for (auto s : samplesToDo) {
        if (samplesConfig.IsMember(s)) {
            std::cout << "IsMember(" << s << "): TRUE" << std::endl;
            if (samplesConfig.CheckMember(s)) std::cout << "CheckMember(" << s << "): TRUE" << std::endl;
            NuConfig tmp = samplesConfig.GetConfig(s);
            samples.push_back(CCQENu::Sample(tmp));
        } else {
            std::cout << "requested sample " << s << " which is not in " << samplesfilename << std::endl;
            assert(0);
        }
    }
    PlotUtils::cuts_t<CVUniverse> noSidebands;
    PlotUtils::constraints_t<CVUniverse> signal, phaseSpace;
    std::map<std::string, PlotUtils::Cutter<CVUniverse> *> selectionCriteria;

    std::vector<std::string> tags;
    // std::string tag;

    std::vector<std::string> selected_reco_tags;  // bkg only needed for recontructed MC
    std::vector<std::string> selected_truth_tags;
    std::vector<std::string> datatags;
    std::vector<std::string> truthtags;
    std::vector<std::string> responsetags;
    std::vector<std::string> types;

    for (auto sample : samples) {
        std::string name = sample.GetName();
        std::string data_tag = name + "___data";
        tags.push_back(data_tag);
        datatags.push_back(data_tag);
        std::cout << " load in cuts for sample " << name << std::endl;
        NuConfig recocuts = cutsConfig.GetValue(sample.GetReco());
        NuConfig phasespace = cutsConfig.GetValue(sample.GetPhaseSpace());
        NuConfig truecuts = cutsConfig.GetValue("data");
        // do data here
        selectionCriteria[data_tag] = new PlotUtils::Cutter<CVUniverse>(
            config_reco::GetCCQECutsFromConfig<CVUniverse>(recocuts),
            std::move(noSidebands),
            config_truth::GetCCQESignalFromConfig<CVUniverse>(truecuts),
            config_truth::GetCCQEPhaseSpaceFromConfig<CVUniverse>(phasespace));

        // now do for signal categories
        std::map<const std::string, CCQENu::Category> categories = sample.GetCategories();

        for (auto category : categories) {
            std::string cname = category.first;
            std::vector<std::string> forlist = category.second.GetFor();
            std::cout << "for ";
            for (auto f : forlist) {
                std::cout << " " << f;
            }
            std::cout << std::endl;
            bool foundcat = false;
            if (catstodoset) {
                for (auto cat : categoriesToDo) {
                    if (cname == cat) {
                        std::cout << "from categoriesToDo found cat " << cname << std::endl;
                        foundcat = true;
                        // break;
                    }
                }
            }
            else {
                for (auto sig : sample.GetSignals()) {
                    if (cname == sig) {
                        std::cout << "from signals found cat " << cname << std::endl;
                        foundcat = true;
                        // break;
                    }
                }
                for (auto bkg : sample.GetBackgrounds()) {
                    if (cname == bkg) {
                        std::cout << "from backgrounds found cat " << cname << std::endl;
                        foundcat = true;
                        // break;
                    }
                }
            }
            if (!foundcat) {
                std::cout << " skipping cat " << cname << " for sample" << name << "because not in signal or backgrounds" << std::endl;
                continue;
            }
            std::string tag;
            if (!dowarp) {
                tag = sample.GetName() + "___" + cname;
                std::cout << "make a tag " << tag << std::endl;
            } else {
                tag = sample.GetName() + "_" + warper.GetTag() + "___" + cname;
                std::cout << "make a warp tag " << tag << std::endl;
            }
            tags.push_back(tag);
            if (!cutsConfig.IsMember(cname)) {
                std::cout << " sample category " << cname << " does not have an associated  cut in " << cutsfilename << std::endl;
                assert(0);
            }
            NuConfig truecuts = cutsConfig.GetValue(cname);
            selectionCriteria[tag] = new PlotUtils::Cutter<CVUniverse>(
                config_reco::GetCCQECutsFromConfig<CVUniverse>(recocuts),
                std::move(noSidebands),
                config_truth::GetCCQESignalFromConfig<CVUniverse>(truecuts),
                config_truth::GetCCQEPhaseSpaceFromConfig<CVUniverse>(phasespace));

            if (IsInVector<std::string>("selected_reco", forlist)) {
                selected_reco_tags.push_back(tag);
                // if (dowarp)
                //     selected_reco_tags.push_back(warptag);
            }
            if (IsInVector<std::string>("selected_truth", forlist)) {
                selected_truth_tags.push_back(tag);
                // if (dowarp)
                //     selected_truth_tags.push_back(warptag);
            }
            if (IsInVector<std::string>("truth", forlist)) {
                truthtags.push_back(tag);
                // if (dowarp)
                //     truthtags.push_back(warptag);
            }
            if (IsInVector<std::string>("response", forlist)) {
                responsetags.push_back(tag);
                // if (dowarp)
                //     responsetags.push_back(warptag);
            }  // // If you're doing the warp, make these tags
            // if (dowarp) {
            //     tag = name + "_" + warper.GetTag() + "___" + cname;
            //     tags.push_back(tag);
            //     std::cout << "make a warp tag " << tag << std::endl;
            //     // Don't need to check if category exists or get the true cuts since that's already done
            //     selectionCriteria[tag] = new PlotUtils::Cutter<CVUniverse>(
            //         config_reco::GetCCQECutsFromConfig<CVUniverse>(recocuts),
            //         std::move(noSidebands),
            //         config_truth::GetCCQESignalFromConfig<CVUniverse>(truecuts),
            //         config_truth::GetCCQEPhaseSpaceFromConfig<CVUniverse>(phasespace));
            // }
        }
    }

    //===========================================================================
    // Get variables and initialize their hists
    //===========================================================================

    // std::vector<std::string> selected_reco_tags;  // bkg only needed for recontructed MC
    // std::vector<std::string> selected_truth_tags;
    // std::vector<std::string> datatags;
    // std::vector<std::string> truthtags;
    // std::vector<std::string> responsetags;
    // std::vector<std::string> types;

    // // here we decide what histograms to fill

    // // TODO: maybe just put into previous loop? Why separate "tags" and the tags for each hist?
    // for (auto sample : samples) {
    //     std::map<const std::string, CCQENu::Category> categories = sample.GetCategories();
    //     std::string data_tag = sample.GetName() + "___data";
    //     datatags.push_back(data_tag);
    //     for (auto category : categories) {
    //         std::string cname = category.first;
    //         std::vector<std::string> forlist = category.second.GetFor();
    //         std::cout << "for ";
    //         for (auto f : forlist) {
    //             std::cout << " " << f;
    //         }
    //         std::cout << std::endl;

    //         // std::string tag = sample.GetName() + "___" + cname;
    //         // std::cout << "make a tag " << tag << std::endl;

    //         // std::string warptag;
    //         std::string tag;
    //         if (dowarp) {
    //             // warptag = sample.GetName() + "_" + warper.GetTag() + "___" + cname;
    //             // std::cout << "make a warp tag " << warptag << std::endl;
    //             tag = sample.GetName() + "_" + warper.GetTag() + "___" + cname;
    //             std::cout << "make a warp tag " << tag << std::endl;
    //         } else {
    //             tag = sample.GetName() + "___" + cname;
    //             std::cout << "make a tag " << tag << std::endl;
    //         }

    //         if (IsInVector<std::string>("selected_reco", forlist)) {
    //             selected_reco_tags.push_back(tag);
    //             // if (dowarp)
    //             //     selected_reco_tags.push_back(warptag);
    //         }
    //         if (IsInVector<std::string>("selected_truth", forlist)) {
    //             selected_truth_tags.push_back(tag);
    //             // if (dowarp)
    //             //     selected_truth_tags.push_back(warptag);
    //         }
    //         if (IsInVector<std::string>("truth", forlist)) {
    //             truthtags.push_back(tag);
    //             // if (dowarp)
    //             //     truthtags.push_back(warptag);
    //         }
    //         if (IsInVector<std::string>("response", forlist)) {
    //             responsetags.push_back(tag);
    //             // if (dowarp)
    //             //     responsetags.push_back(warptag);
    //         }
    //     }
    // }

    for (auto tag : tags) {
        std::cout << "tag: " << tag << std::endl;
    }

    std::string varsFile = config.GetString("varsFile");

    NuConfig configvar;
    if (varsFile != "") {
        configvar.Read(varsFile);
    } else {
        std::cout << " no varsFile" << std::endl;
        exit(1);
    }
    std::string var = configvar.ToString();  

    // new way
    std::vector<std::string> vars1D = config.GetStringVector("AnalyzeVariables");
    std::vector<CCQENu::VariableFromConfig *> variables1D;
    std::map<std::string, CCQENu::VariableFromConfig *> variablesmap1D = GetVariablesFromConfig(vars1D, tags, configvar, doresolution, dotypes, tunedmc, samplesToDo);

    std::vector<std::string> vars2D = config.GetStringVector("Analyze2DVariables");
    std::vector<CCQENu::Variable2DFromConfig *> variables2D;
    // std::map<std::string, CCQENu::Variable2DFromConfig *> variablesmap2D = Get2DVariablesFromConfig(vars2D, variablesmap1D, tags, configvar);
    std::map<std::string, CCQENu::Variable2DFromConfig *> variablesmap2D = Get2DVariablesFromConfig(vars2D, tags, configvar, doresolution, dotypes, tunedmc, samplesToDo);

    std::vector<std::string> varsHD = config.GetStringVector("AnalyzeHyperDVariables");
    std::vector<CCQENu::VariableHyperDFromConfig *> variablesHD;
    // std::map<std::string, CCQENu::VariableHyperDFromConfig *> variablesmapHD = GetHyperDVariablesFromConfig(varsHD, variablesmap1D, tags, configvar);
    std::map<std::string, CCQENu::VariableHyperDFromConfig *> variablesmapHD = GetHyperDVariablesFromConfig(varsHD, tags, configvar, doresolution, dotypes, tunedmc, samplesToDo);

    // here we initialist ghem
#ifdef HYPERDIMAND1D2D
    std::cout << "Initializing 1D histograms..." << std::endl;
    for (auto var1D : variablesmap1D) {
        CCQENu::VariableFromConfig *v = var1D.second;
        v->InitializeMCHistograms(mc_error_bands, selected_reco_tags);
        v->InitializeSelectedTruthHistograms(mc_error_bands, selected_truth_tags);
        v->InitializeDataHistograms(data_error_bands, datatags);
        v->InitializeTruthHistograms(truth_error_bands, truthtags);
        v->InitializeResponse(mc_error_bands, responsetags);
        // v->InitializeTunedMCHistograms(mc_error_bands, truth_error_bands, selected_reco_tags, responsetags);
        v->InitializeTunedMCHistograms(mc_error_bands, truth_error_bands, selected_reco_tags, responsetags, selected_truth_tags, truthtags);
        variables1D.push_back(v);
    }

    std::cout << "Initializing 2D histograms..." << std::endl;
    for (auto var2D : variablesmap2D) {
        CCQENu::Variable2DFromConfig *v = var2D.second;
        v->InitializeMCHistograms2D(mc_error_bands, selected_reco_tags);
        v->InitializeSelectedTruthHistograms2D(mc_error_bands, selected_truth_tags);
        v->InitializeDataHistograms2D(data_error_bands, datatags);
        v->InitializeTruthHistograms2D(truth_error_bands, truthtags);
        v->InitializeResponse2D(mc_error_bands, responsetags);
        // v->InitializeTunedMCHistograms2D(mc_error_bands, truth_error_bands, selected_reco_tags, responsetags);
        v->InitializeTunedMCHistograms2D(mc_error_bands, truth_error_bands, selected_reco_tags, responsetags, selected_truth_tags, truthtags);
        variables2D.push_back(v);
    }

#endif

    std::cout << "Initializing HyperD histograms..." << std::endl;
    for (auto varHD : variablesmapHD) {
        CCQENu::VariableHyperDFromConfig *v = varHD.second;
        v->InitializeMCHistograms(mc_error_bands, selected_reco_tags);
        v->InitializeSelectedTruthHistograms(mc_error_bands, selected_truth_tags);
        v->InitializeDataHistograms(data_error_bands, datatags);
        v->InitializeTruthHistograms(truth_error_bands, truthtags);
        std::cout << " Initialized all hists for HyperD var " << varHD.first << ". About to initialize response... " << std::endl;
        v->InitializeResponse(mc_error_bands, responsetags);
        std::cout << " Initialized response for HyperD var " << varHD.first << std::endl;
        v->InitializeTunedMCHistograms(mc_error_bands, truth_error_bands, selected_reco_tags, responsetags);
        variablesHD.push_back(v);
    }

    // Check if sending events to csv file
    bool mc_reco_to_csv = 0;
    if (config.IsMember("mcRecoToCSV")) {
        mc_reco_to_csv = config.GetBool("mcRecoToCSV");
    }

    std::cout << " just before event loop" << std::endl;
    util.PrintMacroConfiguration("runEventLoop");

    // here we fill them

    //===========================================================================
    // Entry loop and fill
    //===========================================================================
    std::cout << "Loop and Fill Data " << "\n";
    if (!doextended2p2h) {
        LoopAndFillEventSelectionMulti(
            datatags,
            util,
            data_error_bands,
            variables1D,
            variables2D,
            variablesHD,
            kData,
            selectionCriteria,
            model,
            mcRescale,
            closure,
            mc_reco_to_csv,
            dostatusbar,
            doextended2p2h);

        for (auto tag : datatags) {
            // std::cout << "Loop and Fill Data for " << tag << "\n";
            // LoopAndFillEventSelection(tag, util, data_error_bands,
            //                           variables1D, variables2D, variablesHD,
            //                           kData, *selectionCriteria[tag], model,
            //                           mcRescale, warper,
            //                           closure, mc_reco_to_csv, dostatusbar);
            std::cout << "\nCut summary for Data:" << tag << "\n"
                    << *selectionCriteria[tag] << "\n";
            selectionCriteria[tag]->resetStats();
        }
    }

    for (auto tag : selected_reco_tags) {
        unsigned int loc = tag.find("___") + 3;
        std::string cat(tag, loc, string::npos);
        std::string sample(tag, 0, loc - 3);
        mcRescale.SetCat(cat);
    }
    std::cout << "Loop and Fill MC Reco " << "\n";
    LoopAndFillEventSelectionMulti(
        selected_reco_tags,
        util,
        mc_error_bands,
        variables1D,
        variables2D,
        variablesHD,
        kMC,
        selectionCriteria,
        model,
        mcRescale,
        closure,
        mc_reco_to_csv,
        dostatusbar,
        doextended2p2h);

    for (auto tag : selected_reco_tags) {
        // unsigned int loc = tag.find("___") + 3;
        // std::string cat(tag, loc, string::npos);
        // std::string sample(tag, 0, loc - 3);
        // mcRescale.SetCat(cat);
        // std::cout << "Loop and Fill MC Reco  for " << tag << "\n";
        // LoopAndFillEventSelection(tag, util, mc_error_bands,
        //                           variables1D, variables2D, variablesHD,
        //                           kMC, *selectionCriteria[tag], model,
        //                           mcRescale, warper,
        //                           closure, mc_reco_to_csv, dostatusbar, doextended2p2h);
        std::cout << "\nCut summary for MC Reco:" << tag << "\n"
                  << *selectionCriteria[tag] << "\n";
        selectionCriteria[tag]->resetStats();
    }
    std::cout << "Loop and Fill MC Truth " << "\n";
    LoopAndFillEventSelectionMulti(
        truthtags,
        util,
        truth_error_bands,
        variables1D,
        variables2D,
        variablesHD,
        kTruth,
        selectionCriteria,
        model,
        mcRescale,
        closure,
        mc_reco_to_csv,
        dostatusbar,
        doextended2p2h);
    for (auto tag : truthtags) {
        // std::cout << "Loop and Fill MC Truth  for " << tag << "\n";
        // LoopAndFillEventSelection(tag, util, truth_error_bands,
        //                           variables1D, variables2D, variablesHD,
        //                           kTruth, *selectionCriteria[tag], model,
        //                           mcRescale, warper,
        //                           closure, mc_reco_to_csv, dostatusbar, doextended2p2h);
        std::cout << "\nCut summary for MC Truth:" << tag << "\n";
        // this is a special overload to allow printing truth
        (*selectionCriteria[tag]).summarizeTruthWithStats(std::cout);
        selectionCriteria[tag]->resetStats();
    }
    // std::cout << "\nCut summary for MC:\n" << selectionCriteria << "\n";

    // Sync CV hists

    for (auto v : variables1D) v->SyncAllHists();
    for (auto v : variables2D) v->SyncAllHists();
    for (auto v : variablesHD) v->SyncAllHists();

    //===========================================================================
    // Plot
    //===========================================================================

    std::cout << "Done filling. Begin plotting.\n";

    std::string path(in_configfilename);

    std::string base = path.substr(path.find_last_of("/\\") + 1);
    std::string outname = Form("%s_%s_%d.root", config.GetString("outRoot").c_str(), base.c_str(), prescale);
    std::cout << " outname is " << outname << " prescale was " << prescale << std::endl;
    // std::string outname = config.GetString("outRoot")+"_"+in_configfilename+"_"+prescale+".root";
    TFile *out = TFile::Open((dir.append(outname)).c_str(), "RECREATE");

    // dump the json files

    // moved the ToStrings further up to trip any unset environ variables before the loop starts
    // std::string top = config.ToString();
    TNamed topobj("main", top.c_str());
    topobj.Write();
    // std::string var = configvar.ToString();
    TNamed varobj("varsFile", var.c_str());
    varobj.Write();
    // std::string cuts = cutsConfig.ToString();
    TNamed cutsobj("cutsFile", cuts.c_str());
    cutsobj.Write();
    // std::string sam = samplesConfig.ToString();
    TNamed samobj("samplesFile", sam.c_str());
    samobj.Write();

    if (config.IsMember("modeltuneFile")) {
        std::string modeltunestring = modeltuneConfig.ToString();
        TNamed modeltunobj("modeltuneFile", modeltunestring.c_str());
        modeltunobj.Write();
    }

    if (config.IsMember("paramsFile")) {
        std::string params = paramsConfig.ToString();
        TNamed paramsobj("paramsFile", params.c_str());
        paramsobj.Write();
    }


  //std::string git = git::commitHash();
  //TNamed gitobj("gitVersion",git.c_str());
  //gitobj.Write();

    for (auto v : variables1D) {
        std::cout << "Writing 1D hist to file" << std::endl;
        v->WriteAllHistogramsToFile(*out);
    }
    for (auto v : variables2D) {
        std::cout << "Writing 2D hist to file" << std::endl;
        v->WriteAllHistogramsToFile2D(*out);
    }
    for (auto v : variablesHD) {
        std::cout << "Writing HyperD hist to file" << std::endl;
        v->WriteAllHistogramsToFile(*out);
    }

    PlotUtils::MnvH1D *h_pot = new PlotUtils::MnvH1D("POT_summary", "data, mc, Prescaled mc", 3, 0., 3.);

    h_pot->Fill(0.5, util.m_data_pot);
    h_pot->Fill(1.5, util.m_mc_pot);
    h_pot->Fill(2.5, util.m_mc_pot / prescale);  // compensate for prescale
    h_pot->Print();
    h_pot->Write();
    // make compatible with Amit
    TVector2 *pot = new TVector2(util.m_data_pot, util.m_mc_pot / prescale);
    out->WriteTObject(pot, "pot");
    out->Close();
    std::cout << "Successfully wrote everything to file " << outname << std::endl;
    std::cout << "Done" << std::endl;
}
