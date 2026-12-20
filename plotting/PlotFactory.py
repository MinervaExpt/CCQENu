import inspect
from re import L
import sys, os
import ROOT

ROOT.gROOT.SetBatch(True)  # Run in batch mode
import numpy as np
from ROOT import (
    gROOT,
    gStyle,
    TFile,
    THStack,
    TH1D,
    TH2D,
    TCanvas,
    TColor,
    TObjArray,
    TH2F,
    THStack,
    TLegend,
    TLatex,
    TString,
    TPad,
)

# import PlotUtils
from PlotUtils import (
    MnvH1D,
    MnvH2D,
    MnvPlotter,
    HyperDimLinearizer,
    GridCanvas,
    MnvHist,
)
import datetime
import ctypes
import math
import json, re
from optparse import OptionParser
from array import array

mydate = datetime.datetime.now()
month = mydate.strftime("%B")
year = mydate.strftime("%Y")

varinfo_dict = {
    "x": {
        "shortname": "Eavail",
        "shortitle": "E_{Avail}^",
        "longtitle": "Available Energy",
        "units": "GeV",
        "logx": False,
        "logy": True,
    },
    "y": {
        "shortname": "ptmu",
        "shortitle": "p_{T}^",
        "longtitle": "Muon Transverse Momentum",
        "units": "GeV/c",
        "logx": False,
        "logy": False,
    },
    "xy": {"title": "Counts"},
}


# def MakeTotalMCsInCCQENuDict(hist_dict):
#     sig_cats = ["qelike_proton", "qelike_neutron"]
#     bkg_cats = [
#         "chargedpion",
#         "neutralpion",
#         "other",
#         "multipion",
#     ]
#     sig_tot_name = "qelike"
#     bkg_tot_name = "qelikenot"
#     mc_tot_name = "mctot"
#     for a_hist in hist_dict:
#         for b_sample in hist_dict[a_hist]:
#             for c_var in hist_dict[a_hist][b_sample]:
#                 for d_stage in hist_dict[a_hist][b_sample][c_var]:
#                     stage_dict = hist_dict[a_hist][b_sample][c_var][d_stage]
#                     # TODO make total signal, total background, total mc

#                     found_bkgs = True
#                     if sig_tot_name not in stage_dict:
#                         sig_type_dict = {}
#                         first_type = True
#                         for f_inttype in stage_dict[sig_cats[0]]:
#                             if f_inttype not in sig_type_dict:
#                                 sig_type_dict[f_inttype] = {}
#                             for e_cat in sig_cats:
#                                 if first_type:
#                                     tmp_name = (
#                                         stage_dict[e_cat][f_inttype]
#                                         .GetName()
#                                         .replace(e_cat, sig_tot_name)
#                                     )
#                                     sig_type_dict[f_inttype] = stage_dict[e_cat][
#                                         f_inttype
#                                     ].Clone(tmp_name)
#                                 else:
#                                     sig_type_dict[f_inttype].Add(
#                                         stage_dict[e_cat][f_inttype]
#                                     )
#                             first_type = False
#                         hist_dict[a_hist][b_sample][c_var][d_stage][
#                             sig_tot_name
#                         ] = sig_type_dict
#                     if bkg_tot_name not in stage_dict:
#                         bkg_type_dict = {}
#                         first_type = True
#                         for f_inttype in stage_dict[bkg_cats[0]]:
#                             if f_inttype not in bkg_type_dict:
#                                 bkg_type_dict[f_inttype] = {}
#                             for e_cat in bkg_cats:
#                                 if first_type:
#                                     tmp_name = (
#                                         stage_dict[e_cat][f_inttype]
#                                         .GetName()
#                                         .replace(e_cat, bkg_tot_name)
#                                     )
#                                     bkg_type_dict[f_inttype] = stage_dict[e_cat][
#                                         f_inttype
#                                     ].Clone(tmp_name)
#                                 else:
#                                     bkg_type_dict[f_inttype].Add(
#                                         stage_dict[e_cat][f_inttype]
#                                     )
#                             first_type = False
#                         hist_dict[a_hist][b_sample][c_var][d_stage][
#                             bkg_tot_name
#                         ] = bkg_type_dict
#                     if mc_tot_name not in stage_dict:
#                         mctot_type_dict = {}
#                         for f_inttype in hist_dict[a_hist][b_sample][c_var][d_stage][
#                             bkg_tot_name
#                         ]:
#                             tmp_name = (
#                                 hist_dict[a_hist][b_sample][c_var][d_stage][
#                                     bkg_tot_name
#                                 ]
#                                 .GetName()
#                                 .replace(bkg_tot_name, "mctot")
#                             )
#                             mctot_type_dict[f_inttype] = hist_dict[a_hist][b_sample][
#                                 c_var
#                             ][d_stage][bkg_tot_name].Clone(tmp_name)
#                             mctot_type_dict[f_inttype].Add(
#                                 hist_dict[a_hist][b_sample][c_var][d_stage][
#                                     sig_tot_name
#                                 ]
#                             )
#                         hist_dict[a_hist][b_sample][c_var][d_stage][
#                             "mctot"
#                         ] = mctot_type_dict
#     return hist_dict


def MakePlotDir(subdir=""):
    """
    Subdir is the one for all plots that this script should ouptut. You will need to add
    any other subdirs in the script itself (e.g. based off input file name)
    """
    plotdir = ""
    base_plotdir = os.environ.get("PLOTSLOC")
    if base_plotdir != None:
        plotdir = os.path.join(base_plotdir, month + year)
    else:
        plotdir = os.path.join("/Users/nova/git/plots/", month + year)
    if not os.path.exists(plotdir):
        print("Can't find plot dir. Making it now... ", plotdir)
        os.makedirs(plotdir)
    if subdir == "":
        return plotdir
    if not os.path.exists(os.path.join(plotdir, subdir)):
        print(
            "Can't find plot dir. Making it now... ",
            os.path.join(plotdir, subdir),
        )
        os.makedirs(os.path.join(plotdir, subdir))
    return os.path.join(plotdir, subdir)


def MakeThesisPlotDir(subdir=""):
    plotdir = ""
    base_plotdir = os.environ.get("THESISPLOTDIR")
    if base_plotdir == None:
        return plotdir
    plotdir = base_plotdir
    if not os.path.exists(plotdir):
        print("Can't find plot dir. Making it now... ", plotdir)
        os.makedirs(plotdir)
    if subdir == "":
        return plotdir
    if not os.path.exists(os.path.join(plotdir, subdir)):
        print(
            "Can't find plot dir. Making it now... ",
            os.path.join(plotdir, subdir),
        )
        os.makedirs(os.path.join(plotdir, subdir))
    return os.path.join(plotdir, subdir)


class PlotFactory:
    dummy_varinfo = {
        "shortname": "",
        "shorttitle": "",
        "longtitle": "",
        "units": "units",
        "logx": False,
        "logy": False,
    }
    normalcatgroup = [
        "qelike",
        "chargedpion",
        "neutralpion",
        "other",
    ]
    sigbkgcatgroup = ["qelike", "qelikenot"]

    def __init__(self, main_config, samplestodo="QElike"):
        self.do_modelcomp = False
        self.do_datacomp = False
        self.modelstodo = []
        # Set the mainconfig. This does a whole lot under the hood.
        self.SetMainConfig(main_config)

        # set up the hists
        self.hist_list = self.GetInputHistList()

        # Sets up the vars to do based on input hists and what you say you want
        self.SetVarsToDo()
        self.SetSamplesToDo()

        # Sets up the studies you want to do, really used just for blobs for now
        self.SetStudyInfoToDo()

    def __contains__(self, attribute_name):
        # Helper to check if something is stored in this
        return hasattr(self, attribute_name)

    def SetMainConfig(self, i_driver_config):
        """
        Set up the main config
        """
        if type(i_driver_config) == str:
            print("PlotFactory: Opening main config %s" % i_driver_config)
            # driver_config = json.loads(re.sub("//.*", "", i_driver_config, flags = re.MULTILINE))
            with open(os.path.expandvars(i_driver_config), "r", encoding="utf-8") as file:
                file_data = file.read()
                driver_config = json.loads(re.sub("//.*", "", file_data, flags=re.MULTILINE))
        elif type(i_driver_config) == dict:
            print("PlotFactory: Reading main config")
            driver_config = i_driver_config
        else:
            print("ERROR: main config looks like the wrong type. Exiting...")
            sys.exit(1)

        self.driver_config = driver_config

        if "outfilepath" in driver_config:
            self.outfile_path = driver_config["outfilepath"]
        else:
            self.outfile_path = os.getcwd()
        print("PlotFactory: will put plots in this location: ", self.outfile_path)
        if not os.path.exists(self.outfile_path):
            print("WARNING: requested outfile path doesn't exist. Making it now...")
            os.makedirs(self.outfile_path)

        # TODO maybe check these too, e.g. in case you're doing warping studies
        if "catgroupstodo" in driver_config:
            self.catgroupstodo = driver_config["catgroupstodo"]
        else:
            self.catgroupstodo = ["normal"]

        if "typecatgroupstodo" in driver_config:
            self.typecatgroupstodo = driver_config["typecatgroupstodo"]
        else:
            self.typecatgroupstodo = ["sigbkg"]

        if "stagestodo" in driver_config:
            self.stagestodo = driver_config["stagestodo"]
        else:
            self.stagestodo = ["reconstructed"]

        print("stagestodo:", self.stagestodo)
        if "plotstyleconfigFile" in driver_config:
            plotstyle_config_path = driver_config["plotstyleconfigFile"]
            self.SetPlotStyleConfig(os.path.expandvars(plotstyle_config_path))

        self.base_model = "MnvTunev2.0.1"
        if "basemodel" in driver_config:
            self.base_model = driver_config["basemodel"]

        self.ratio_ref = "mctot"
        if "ratioref" in driver_config:
            self.ratio_ref = driver_config["ratioref"]

        self.typestacks = driver_config["typestacks"]
        self.catstacks = driver_config["catstacks"]
        self.ratiostacks = driver_config["ratiostacks"]

        if "inputfiles" in driver_config:
            inputfiles_dict_list = driver_config["inputfiles"]
            if len(inputfiles_dict_list) != 0:
                self.inputfiles_dict_list = inputfiles_dict_list

        if "mccatconfigFile" in driver_config:
            mccat_config_path = driver_config["mccatconfigFile"]
            self.SetMCCatConfig(os.path.expandvars(mccat_config_path))
        if "particlecatconfigFile" in driver_config:
            particlecat_config_path = driver_config["particlecatconfigFile"]
            self.SetParticleCatConfig(os.path.expandvars(particlecat_config_path))
        if "stageconfigFile" in driver_config:
            stage_config_path = driver_config["stageconfigFile"]
            self.SetStageConfig(os.path.expandvars(stage_config_path))
        if "variableconfigFile" in driver_config:
            variable_config_path = driver_config["variableconfigFile"]
            self.SetVariableConfig(os.path.expandvars(variable_config_path))
        if "variableconfigFile" in driver_config:
            variable_config_path = driver_config["variableconfigFile"]
            self.SetVariableConfig(os.path.expandvars(variable_config_path))
        if "modelinfoconfigFile" in driver_config:
            modelinfo_config_path = driver_config["modelinfoconfigFile"]
            self.SetModelInfoConfig(os.path.expandvars(modelinfo_config_path))

        if "modelcompfilelist" in driver_config:
            self.modelcomp_path_list = driver_config["modelcompfilelist"]
            if "modelcomptodo" in driver_config:
                self.modelcomptodo = driver_config["modelcomptodo"]
                if len(self.modelcomptodo) != 0:
                    self.do_modelcomp = True
        if "datacompfilelist" in driver_config:
            self.datacomp_path_list = driver_config["datacompfilelist"]
            # self.do_datacomp = True
            if "datacomptodo" in driver_config:
                self.datacomptodo = driver_config["datacomptodo"]
                if len(self.datacomptodo) != 0:
                    self.do_datacomp = True

        if "errorsumm" in driver_config:
            self.errorsumm = driver_config["errorsumm"]
            if len(self.errorsumm) != 0:
                self.do_errorsumm = True

        # TODO
        errorsumm_config_path = driver_config["particlecatconfigFile"]

    def SetMCCatConfig(self, file_path):
        with open(file_path, "r", encoding="utf-8") as file:
            file_data = file.read()
            config = json.loads(re.sub("//.*", "", file_data, flags=re.MULTILINE))

        catgroups = config["groups"]
        typecatgroups = config["groups"]
        self.catgroups = {
            key: value
            for key, value in catgroups.items()
            if key in self.catgroupstodo or key in self.typecatgroupstodo
        }
        self.typecatgroups = {
            key: value for key, value in typecatgroups.items() if key in self.typecatgroupstodo
        }

        self.signalcats = config["signalcats"]
        self.backgroundcats = config["backgroundcats"]
        self.catcombo = config["catcombo"]

        # This sets up the signal and background types. It kind of depends on the cat breakdown
        tmp_inttypes = [0, 1, 2, 3, 4, 8]
        signaltypes_dict = {}
        backgroundtypes_dict = {}
        for catgroup in self.typecatgroups:
            tmp_signaltypes = []
            tmp_backgroundtypes = []
            i = 0
            for cat in self.typecatgroups[catgroup]:
                if cat in self.signalcats:
                    tmp_signaltypes += [inttype * i for inttype in tmp_inttypes]
                else:  # if cat in self.backgroundcats:
                    tmp_backgroundtypes += [inttype * i for inttype in tmp_inttypes]
                i += 1
            signaltypes_dict[catgroup] = tmp_signaltypes
            backgroundtypes_dict[catgroup] = tmp_backgroundtypes
        self.signaltypes_dict = signaltypes_dict
        self.backgroundtypes_dict = backgroundtypes_dict

        self.catnames = config["catnames"]
        if "catscolors" in config:
            self.catscolors = {
                key: self.TranslateColorStrToInt(value)
                for (key, value) in config["catscolors"].items()
            }

        self.typesnames = {int(key): value for key, value in config["typesnames"].items()}
        self.typescolors = {
            int(key): self.TranslateColorStrToInt(value)
            for key, value in config["typescolors"].items()
        }
        self.typesorder = [int(inttype) for inttype in config["typesorder"]]

        self.samplenames = config["samplenames"]

    # TODO
    def SetParticleCatConfig(self, file_path):
        with open(file_path, "r", encoding="utf-8") as file:
            file_data = file.read()
            config = json.loads(re.sub("//.*", "", file_data, flags=re.MULTILINE))
        self.particlegroup = config["particlegroup"]
        self.binpidnames = config["binpidnames"]
        self.particlenames = config["particlenames"]
        if "particlecolors" in config:
            self.particlecolors = {
                key: self.TranslateColorStrToInt(value)
                for (key, value) in config["particlecolors"].items()
            }
        self.particlecombos = config["particlecombos"]
        return

    def SetStageConfig(self, file_path):
        with open(file_path, "r", encoding="utf-8") as file:
            file_data = file.read()
            config = json.loads(re.sub("//.*", "", file_data, flags=re.MULTILINE))
        # The raw dicts
        stages_dict = config["stages"]
        mcstages_dict = config["mcstages"]
        datastages_dict = config["datastages"]
        stagetuning_dict = config["stagetunecombo"]

        # The same dicts with only the stages you want to do
        # This is all the stages with information about them
        self.stages_dict = {
            key: value for key, value in stages_dict.items() if key in self.stagestodo
        }
        # These are the stages that need data
        self.mcstages_dict = {
            key: value for key, value in mcstages_dict.items() if key in self.stagestodo
        }
        # These are the stages that need mc
        self.datastages_dict = {
            key: value for key, value in datastages_dict.items() if key in self.stagestodo
        }
        # This is the combinations of tuned/untuned data and mc that you use
        self.stagetuning_dict = {
            key: value for key, value in stagetuning_dict.items() if key in self.stagestodo
        }

    def SetVariableConfig(self, file_path):
        with open(file_path, "r", encoding="utf-8") as file:
            file_data = file.read()
            config = json.loads(re.sub("//.*", "", file_data, flags=re.MULTILINE))
        self.varinfo_config = config["vars"]
        return

    def SetModelInfoConfig(self, file_path):
        with open(file_path, "r", encoding="utf-8") as file:
            file_data = file.read()
            config = json.loads(re.sub("//.*", "", file_data, flags=re.MULTILINE))
        self.modelinfo_config = config["mcmodels"]
        # TODO make a master_modelinfo_dict a la varinfo_dict
        return

    # TODO
    def SetErrorSummConfig(self, file_path):
        return

    def SetPlotStyleConfig(self, file_path):
        with open(file_path, "r", encoding="utf-8") as file:
            file_data = file.read()
            config = json.loads(re.sub("//.*", "", file_data, flags=re.MULTILINE))
        self.plotstyle_config = config
        self.rootcolorenum = config["rootcolorenum"]

        self.typesnames = {int(key): value for key, value in config["typesnames"].items()}
        self.typescolors = {
            int(key): self.TranslateColorStrToInt(value)
            for key, value in config["typescolors"].items()
        }
        self.catnames = config["catnames"]
        print(config["catscolors"].items())
        self.catscolors = {
            key: self.TranslateColorStrToInt(value)
            for (key, value) in config["catscolors"].items()
        }
        self.samplenames = config["samplenames"]

        if "1D" in config:
            self.line_width_1d = config["1D"]["linewidth"]
            self.data_marker_size_1d = config["1D"]["datamarkersize"]
            self.end_error_size_1d = config["1D"]["enderrorsize"]
        if "2D" in config:
            self.line_width_2d = config["2D"]["linewidth"]
            self.data_marker_size_2d = config["2D"]["datamarkersize"]
            self.end_error_size_2d = config["2D"]["enderrorsize"]

        self.band_alphalevel = 0.3
        if "bandalpha" in config:
            self.band_alphalevel = config["bandalpha"]
        if "samplesinfo" in config:
            self.samples_plotstyle = config["samplesinfo"]

    def TranslateColorStrToInt(self, i_str):
        """
        This converts string for a root color to the root enum.
        Args:
            i_str (str): the color name that maps to the enum for root colors
        Returns:
            color_int (int): the int for the color used in root
        """
        if type(i_str) == int:
            return i_str

        if i_str in self.rootcolorenum:
            return self.rootcolorenum[i_str]

        # If you asked for a lighter or darker color
        if "_light" in i_str:
            tmp_str = i_str.replace("_bright", "")
            return ROOT.TColor.GetColorBright(self.rootcolorenum[i_str])
        if "_dark" in i_str:
            tmp_str = i_str.replace("_dark", "")
            return ROOT.TColor.GetColorDark(self.rootcolorenum[tmp_str])

        # If you added or subtracted from it
        if "+" in i_str:
            tmp_str = i_str.split("+")[0]
            shift = i_str.split("+")[1]
            return self.rootcolorenum[tmp_str] + shift
        if "-" in i_str:
            tmp_str = i_str.split("-")[0]
            shift = i_str.split("-")[1]
            return self.rootcolorenum[tmp_str] - shift

        for key in self.rootcolorenum:
            if key in i_str:
                return self.rootcolorenum[key]

        return 1

    def SetSamplesToDo(self):
        available_samples = []
        for histdict in self.hist_list:
            if histdict["sample"] not in available_samples:
                available_samples.append(histdict["sample"])

        tmp_samplestodo = []
        if "samplestodo" in self.driver_config:
            tmp_samplestodo = self.driver_config["samplestodo"]

        # if len(tmp_samplestodo) == 0:
        #     self.samplestodo = available_samples
        #     return

        samplestodo = [sample for sample in tmp_samplestodo if sample in available_samples]
        if len(samplestodo) == 0:
            samplestodo = available_samples
        self.samplestodo = samplestodo
        print("samplestodo: ", samplestodo)

    def SetStudyInfoToDo(self):
        """
        This mostly handles the things you need for blob studies, maybe warps
        """
        available_studies = []
        for histdict in self.hist_list:
            if histdict["studyinfo"] not in available_studies:
                available_studies.append(histdict["studyinfo"])

        # tmp_samplestodo = []
        # if "samplestodo" in self.driver_config:
        #     tmp_samplestodo = self.driver_config["samplestodo"]

        # if len(tmp_samplestodo) == 0:
        #     self.samplestodo = available_samples
        #     return

        # samplestodo = [sample for sample in tmp_samplestodo if sample in available_samples]
        # if len(samplestodo) == 0:
        #     samplestodo = available_samples
        self.studiestodo = available_studies
        print("studystodo: ", available_studies)

    def SetVarsToDo(self):
        """
        Find the vars you want to do and the vars you can do based on members. Assign a list of the intersection of those.
        """
        print("PlotFactory: \tFinding what vars to do")
        # First find the vars available to you
        available_vars = []
        for histdict in self.hist_list:
            if histdict["var"] not in available_vars:
                available_vars.append(histdict["var"])

        tmp_varstodo = []
        if "varstodo" in self.driver_config:
            if len(self.driver_config["varstodo"]) != 0:
                tmp_varstodo = self.driver_config["varstodo"]
        elif "varstodo" in self:
            tmp_varstodo = self.varstodo
        varstodo = [var for var in available_vars if var in tmp_varstodo]
        if len(varstodo) == 0:
            varstodo = available_vars
        self.varstodo = varstodo
        print("varstodo: ", self.varstodo)

        master_varinfo_dict = {}
        for var in self.varstodo:
            varlist = [var]
            if "_" in var:
                varlist = var.split("_")
            tmp_varinfo_dict = {}
            for i in range(len(varlist)):
                if i == 0:
                    axis = "x"
                elif i == 1:
                    axis = "y"
                # elif i == 2: axis = "z"
                else:
                    print("something wrong, bad var has too many _ %s" % varlist[i])
                    sys.exit(1)
                if varlist[i] in self.varinfo_config:
                    tmp_varinfo_dict[axis] = self.varinfo_config[varlist[i]]
                else:
                    print(
                        ">>>>>>>>>>>>>> Missing var %s in varconfig. Using dummy for now."
                        % varlist[i]
                    )
                    tmp_dummy_varinfo = self.dummy_varinfo
                    tmp_dummy_varinfo["shortname"] = varlist[i]
                    tmp_dummy_varinfo["shorttitle"] = varlist[i]
                    tmp_dummy_varinfo["longtitle"] = varlist[i]
                    tmp_varinfo_dict[axis] = tmp_dummy_varinfo
            master_varinfo_dict[var] = tmp_varinfo_dict
        self.master_varinfo_dict = master_varinfo_dict

    def GetInputHistList(self, i_file_dict_list=[]):
        """
        This looks at files in a dict, with the path, the model used, and "istuned" set for analyze hists.
        This expects hists to have CCQENu style hist naming or anlyze style. You can use this for modelcomp and datacomp too maybe
        """
        tmp_file_dict_list = i_file_dict_list
        if len(tmp_file_dict_list) == 0:
            tmp_file_dict_list = self.inputfiles_dict_list

        # Now build the list, will take multiple inputs
        hist_dict_list = []
        for file_dict in tmp_file_dict_list:
            # # Old way of doing it
            # model = "MnvTunev2.0.1"
            # if "model" in file_dict:
            #     model = file_dict["model"]
            # if "modelstodo" not in self:
            #     self.modelstodo = []
            # opts = ["dotuned", "dountuned"]
            # dotuned = False
            # dountuned = False
            # if "istuned" in file_dict:
            #     istuned = file_dict["istuned"]
            #     if istuned:
            #         opts = ["dotuned"]
            #         dotuned = True
            #     else:
            #         opts = ["dountuned"]
            #         dountuned = True
            # else:
            #     dotuned = True
            #     dountuned = True
            # New way of doing it
            if "info" in file_dict:
                infodict = file_dict["info"]
                model = infodict["model"]
                if "istuned" in infodict:
                    istuned = infodict["istuned"]
                    if istuned == "both":
                        dotuned = True
                        dountuned = True
                        opts = ["dountuned", "dotuned"]
                    elif istuned == "untuned":
                        dotuned = False
                        dountuned = True
                        opts = ["dountuned"]
                    elif istuned == "tuned":
                        dotuned = True
                        dountuned = False
                        opts = ["dotuned"]
                    else:
                        dotuned = True
                        dountuned = True
                        opts = ["dountuned", "dotuned"]
                else:
                    dotuned = True
                    dountuned = True
                    opts = ["dountuned", "dotuned"]

                study = infodict["study"]
                studyinfo = {}
                if study == "blobs":
                    blobtype = infodict["blobinfo"]["blobtype"]
                    blobsel = infodict["blobinfo"]["blobsel"]
                    studyinfo["blobtype"] = blobtype
                    studyinfo["blobsel"] = blobsel
            POTScale = -1.0
            if "analyze9" in file_dict["file"] or "potscaled" in file_dict["file"]:
                POTScale = -1.0
            print("Looking at file %s" % file_dict["file"])
            print("\t with model %s, \tdotuned: %s, \tdountuned: %s" % (model, dotuned, dountuned))
            tmp_dict_list = self.MakeHistDictListFromFile(
                i_file=file_dict["file"],
                model=model,
                POTScale=POTScale,
                opts=opts,
                dotuned=dotuned,
                dountuned=dountuned,
                studyinfo=studyinfo,
            )
            hist_dict_list += tmp_dict_list
            print("Number of hists so far:", len(hist_dict_list))
        # Return it
        return hist_dict_list

    def GetHyperDBinning(self, varsFile, varHD_name):
        bins = []
        bigvarconfig_dict = json.loads(re.sub("//.*", "", varsFile, flags=re.MULTILINE))
        if varHD_name in bigvarconfig_dict["HyperD"].keys():
            varHDconfig = bigvarconfig_dict["HyperD"][varHD_name]
            axisvars = varHDconfig["vars"]
        else:
            axisvars = varHD_name.split("_")
        vars1Dconfig = bigvarconfig_dict["1D"]
        for var in axisvars:
            varconfig = vars1Dconfig[var]
            if "bins" in varconfig.keys():
                bins1D = [float(bin) for bin in varconfig["bins"]]
                bins.append(bins1D)
                continue
            elif "nbins" in varconfig.keys():
                min = varconfig["min"]
                max = varconfig["max"]
                width = (max - min) / varconfig["nbins"]
                bins1D = [min + bin * width for bin in range(0, varconfig["nbins"] + 1)]
                # print(bins1D)
                bins.append(bins1D)
        # print(bins)
        return bins

    def MakeHistDictListFromFile(
        self,
        i_file,
        model="MnvTunev2.0.1",
        POTScale=-1.0,
        opts=["dotuned", "dountuned"],
        dotuned=True,
        dountuned=True,
        studyinfo={},
    ):
        """
        Set up the list of hists with a dict of info about them

        Args:
            i_file (TFile)
            model (str)
            opts (list of str): set dotuned if you want tuned hists, set dountuned to do those

        """
        hist_dict_list = []
        with ROOT.TFile.Open(i_file, "READONLY") as tmp_file:
            # keys = i_file.GetListOfKeys()
            keys = tmp_file.GetListOfKeys()
            for k in keys:
                name = k.GetName()
                inttype = 0
                if "___" in name:
                    parse = name.split("___")
                    if len(parse) < 5:
                        continue
                    hist = parse[0]
                    sample = parse[1]
                    cat = parse[2]
                    variable = parse[3]
                    stage = parse[4]  # equivalent to recotrutype
                    tuned = "tuned"
                    if "tuned" not in stage:
                        tuned = "untuned"
                    if "tuned" in stage:
                        tuned = "tuned"
                        stage = stage.replace("_tuned", "")
                    if tuned == "tuned" and not dotuned:
                        continue
                    if tuned == "untuned" and not dountuned:
                        continue
                    # if "tuned" in stage and not dotuned:
                    #     continue
                    # if "tuned" in stage and dotuned:
                    #     tuned = "tuned"
                    #     stage = stage.replace("_tuned", "")
                    # # if "tuned" in stage and dountuned:
                    # #     continue
                    # if "tuned" not in stage and dountuned:
                    #     tuned = "untuned"
                    # if "tuned" not in stage and not dountuned:
                    #     continue
                    if "types" in stage:
                        if int(stage.split("_")[-1]) == 0:
                            continue
                        tmp_inttype = int(stage.split("_")[-1])
                        stage = stage.replace("_types_%s" % (parse[4].split("_")[-1]), "")
                        if tmp_inttype == 0:
                            continue
                        inttype = tmp_inttype
                    if "response" in stage:
                        if "migration" in stage:
                            stage = "migration"
                        else:
                            continue
                elif "_" in name and "___" not in name:
                    # No way to check for analyze hists if they're tuned other than knowing before hand
                    if "dotuned" in opts:
                        tuned = "tuned"
                    if "dountuned" in opts:
                        tuned = "untuned"
                    if type(tmp_file.Get(name)) not in [
                        type(MnvH1D()),
                        type(MnvH2D()),
                        type(TH1D()),
                        type(TH2D()),
                    ]:
                        continue
                    parse = name.split("_")
                    if parse[0] not in ["h", "h2D"]:
                        continue
                    if len(parse) < 3:
                        continue
                    hist = parse[0]
                    sample = parse[1]
                    variable = parse[2]
                    shift = 0
                    if hist == "h2D":
                        variable += "_" + parse[3]
                        shift = 1
                    # TODO need to figure out if mc_tot, mc_bkg_tot, signalfraction, bkgfraction ,etc should be kept...
                    # if parse[3+shift] in ["mc","signalfraction", "bkgfraction",]:
                    #     continue
                    if parse[3 + shift] in [
                        "efficiency",
                        "sigmaMC",
                        "mc",
                        "signalfraction",
                        "bkgfraction",
                    ]:
                        cat = "qelike"
                    else:
                        cat = "data"
                    typeshift = 0
                    if "types" in parse:
                        if int(parse[-1]) == 0:
                            continue
                        tmp_inttype = int(parse[-1])
                        if tmp_inttype == 0:
                            continue
                        inttype = tmp_inttype

                        typeshift = 2

                    stage = parse[len(parse) - typeshift - 1]
                    if "unfold" in stage and "unfolded" not in stage:
                        stage.replace("unfold", "unfolded")  # maybe this has been fixed...
                    tmp_POTScale = -1.0
                    is_analyze = True
                else:
                    continue
                h = tmp_file.Get(name).Clone()
                h.SetDirectory(ROOT.nullptr)
                if type(h) not in [
                    type(MnvH1D()),
                    type(MnvH2D()),
                    type(TH1D()),
                    type(TH2D()),
                ]:

                    continue
                if h.GetEntries() <= 0:
                    if inttype % 10 not in [4]:
                        continue
                h = self.MakeHistPretty(
                    i_hist=h, cat=cat, inttype=inttype, sample=sample, model=model
                )
                if model not in self.modelstodo:
                    self.modelstodo.append(model)
                # This is needed to deal with mcpid hists
                ismcpid = False
                if "MCPID" in variable.split("_")[-1] and hist == "hHD":
                    # print("~~~~~~~~~~~~~~~~~~~", variable)
                    if "varsFile" in keys:
                        varsFile = tmp_file.Get("varsFile").GetTitle()
                    else:
                        varsFile = tmp_file.Get("varsFile_5A").GetTitle()
                    bins = self.GetHyperDBinning(varsFile, variable)
                    variable = variable.replace("_%s" % (variable.split("_")[-1]), "")
                    if "mcpid_hdbinning" in self:
                        self.mcpid_hdbinning[variable] = bins
                    else:
                        self.mcpid_hdbinning = {variable: bins}
                    ismcpid = True
                elif "MCPID" in variable.split("_")[-1] and hist == "h2D":
                    variable = variable.split("_")[0]
                    ismcpid = True
                tmp_dict = {
                    "hist": h,
                    "sample": sample,
                    "cat": cat,
                    "var": variable,
                    "inttype": inttype,
                    "tuned": tuned,
                    "stage": stage,
                    "model": model,
                    "ismcpid": ismcpid,
                    "studyinfo": studyinfo,
                }
                hist_dict_list.append(tmp_dict)
        return hist_dict_list

    def MakeInputDataHistDict(
        self,
        whichmodel,
        whichsample,
        whichvar,
        whichstage="reconstructed",
        dotuned="tuned",
        whichstudyinfo={},
    ):
        out_dict = {}
        for hist_dict in self.hist_list:
            if hist_dict["var"] != whichvar:
                continue
            if hist_dict["cat"] != "data":
                continue
            if hist_dict["stage"] != whichstage:
                continue
            if hist_dict["sample"] != whichsample:
                continue
            if hist_dict["model"] != whichmodel:
                print("badmodel", hist_dict["model"])
                continue
            if dotuned != hist_dict["tuned"]:
                continue
            badstudyinfo = False
            for info in whichstudyinfo:
                if info not in hist_dict["studyinfo"]:
                    badstudyinfo = True
                    break
                if whichstudyinfo[info] != hist_dict["studyinfo"][info]:
                    badstudyinfo = True
                    break
            if badstudyinfo:
                continue
            hist = hist_dict["hist"].Clone()
            hist.Print()
            dodatacomp = False
            out_dict_key = hist_dict["model"]

            if hist_dict["model"] == self.base_model:
                out_dict_key = "base"
            elif self.do_datacomp:
                dodatacomp = True

            out_dict[out_dict_key] = self.MakeHistPretty(
                i_hist=hist,
                cat="data",
                datacomp=dodatacomp,
                modelcomp=False,
                sample=hist_dict["sample"],
                model=whichmodel,
            )
        # TODO need to order these
        return out_dict

    def MakeInputMCHistDict(
        self,
        whichmodel,
        whichsample,
        whichvar,
        whichstage="reconstructed",
        dotuned="tuned",
        catgroup=[],
        dotypes=False,
        whichstudyinfo={},
    ):
        """
        Build the input dict for mc hists. These are handled differently than data
        bc you need to build some cats out of subcats sometimes, types also don't have
        systematics, so we need to build the mctot out of the regular cat hists

        Args:
            whichsample (str): sample you want
            whichvar (str): variable you want for the hists
            whichstage (str): the stage of the xsec, default to reco bc that is most common
            dotuned (str): set to "tuned" or "untuned". This is mostly for dealing with analyzev9 outputs which puts tuned and untuned separately and doesn't label them
            catgroup (list of str): list of categories to do. defaults to member functions if blank
            dotypes (bool): if you want types instead, set this. This will index on inttype for the dict, rather than cat. It will also build mctot's out of cat hists with systs
        """
        if len(catgroup) == 0:
            if dotypes:
                catgroup = self.sigbkgcatgroup
            else:
                catgroup = self.normalcatgroup
        # This is to deal with mcpid hists
        if "blobsel" in whichstudyinfo:
            ismcpid = True
        # We have to build a dict of all hists in self.hist_list keyed to cats of dicts keyed to inttypes that points to the index in hist_list
        tmp_cattype_dict = {}
        for i in range(len(self.hist_list)):
            if self.hist_list[i]["cat"] == "data":
                continue
            if self.hist_list[i]["model"] != whichmodel:
                print("badmodel:%s, wanted model: %s" % (self.hist_list[i]["model"], whichmodel))
                continue
            if self.hist_list[i]["sample"] != whichsample:
                continue
            if self.hist_list[i]["var"] != whichvar:
                continue
            if self.hist_list[i]["stage"] != whichstage:
                continue
            if ismcpid and not self.hist_list[i]["ismcpid"]:
                continue
            badstudyinfo = False
            for info in whichstudyinfo:
                if info not in self.hist_list[i]["studyinfo"]:
                    badstudyinfo = True
                    break
                if whichstudyinfo[info] != self.hist_list[i]["studyinfo"][info]:
                    badstudyinfo = True
                    break
            if badstudyinfo:
                continue
            # This makes sure you only get the total for the cat if doing cats. If doing types you want all of them including the sum for the cat
            if not dotypes and self.hist_list[i]["inttype"] != 0:
                continue
            if dotuned != self.hist_list[i]["tuned"]:
                continue
            # self.hist_list[i]["hist"].Print()
            cat = self.hist_list[i]["cat"]
            if cat not in tmp_cattype_dict:
                tmp_cattype_dict[cat] = {}
            inttype = self.hist_list[i]["inttype"]
            if inttype not in tmp_cattype_dict[cat]:
                tmp_cattype_dict[cat][inttype] = i
            # if self.hist_list[i]["ismcpid"]:
            #     ismcpid = True
            else:
                if (
                    self.hist_list[i]["hist"].Integral()
                    != self.hist_list[tmp_cattype_dict[cat][inttype]]["hist"].Integral()
                ):
                    print(
                        "PlotFactory.MakeInputMCHistDict: \tWARNING found two duplicate hists that have different integrals. Skipping the new one."
                    )
                    print("found inttype %s that is already in cat %s" % (str(inttype), cat))
                    print("previous hist:")
                    self.hist_list[tmp_cattype_dict[cat][inttype]]["hist"].Print()
                    print("duplicate hist:")
                    self.hist_list[i]["hist"].Print()
        if len(tmp_cattype_dict) == 0:
            return {}
        # This is used to tell what cat each subcat belongs to (e.g {"chargedpion": "qelikenot","neutralpion":"qelikenot"})
        tmp_dict, key = self.BuildCatGroupDict(whichmodel, catgroup, dotypes, tmp_cattype_dict)
        # Now make the mctot's
        if "mctot" not in tmp_dict:
            first = True
            first_key = list(tmp_dict.keys())[0]
            first_hist_cat = first_key
            if dotypes:
                first_hist_cat = catgroup[int(first_key * 0.1)]
            # print("Adding %s to mctot" % (tmp_dict[first_key].GetName()))
            mctot_name = tmp_dict[first_key].GetName().replace(first_hist_cat, "mctot")
            mctot = tmp_dict[first_key].Clone(mctot_name)
            for key in tmp_dict:
                if dotypes:
                    if key % 10 != 0:
                        continue
                if key == first_key:
                    continue
                # print("Adding %s to mctot" % (tmp_dict[key].GetName()))
                mctot.Add(tmp_dict[key])
        mctot = self.MakeHistPretty(
            i_hist=mctot,
            cat="mctot",
            sample=whichsample,
            inttype=0,
            model=whichmodel,
        )
        mctot.SetTitle(self.modelinfo_config[whichmodel]["shortname"])
        tmp_dict["mctot"] = mctot.Clone()
        del mctot
        key_order = ["mctot"]
        if dotypes:
            for i in range(len(catgroup)):
                for inttype in self.typesorder:
                    key = inttype + 10 * i
                    if key not in tmp_dict:
                        continue
                    key_order.append(key)
        else:
            # key_order += catgroup[:]
            key_order += [cat for cat in catgroup if cat in tmp_dict]

        # This is what goes out. We need to order the hists
        ordered_out_dict = {}
        for key in key_order:
            ordered_out_dict[key] = tmp_dict[key].Clone()
        if ismcpid:
            if len(ordered_out_dict) == 0:
                return {}
            ordered_out_dict = self.GetParticleHistDict(
                i_hist_dict=ordered_out_dict,
                whichvar=whichvar,
                model=whichmodel,
            )
        del tmp_dict
        return ordered_out_dict

    def BuildCatGroupDict(self, whichmodel, catgroup, dotypes, tmp_cattype_dict):
        my_subcattocat_dict = {}
        # check if the cats you need are in the input dict, if not check if their subcats are defined
        for cat in catgroup:
            if cat in tmp_cattype_dict:
                my_subcattocat_dict[cat] = cat
                continue
            if cat in self.catcombo:
                foundcombo = False
                for combo in self.catcombo[cat]:
                    foundsubcats = True
                    for subcat in combo:
                        if subcat not in tmp_cattype_dict:
                            foundsubcats = False
                            break
                    if foundsubcats:
                        foundcombo = True
                        for subcat in combo:
                            my_subcattocat_dict[subcat] = cat
                        break
                if not foundcombo:
                    print(
                        "PlotFactory.MakeInputMCHistDict: \tWARNING could not find subcats for cat %s. Will be skipping it..."
                        % (cat)
                    )
            else:  # if cat not in self.catcombo:
                print(
                    "PlotFactory.MakeInputMCHistDict: \tWARNING could not find hists for requested cat %s and it is not configured in catcombos. Skipping it..."
                    % (cat)
                )
        # Start building the dict to use for the returned dict
        tmp_dict = {}
        for subcat in my_subcattocat_dict:
            # This should be the requested cat that this subcat is a part of
            cat = my_subcattocat_dict[subcat]
            do_catcombo = False
            if subcat != cat:
                do_catcombo = True
            for inttype in tmp_cattype_dict[subcat]:
                hist_dict = self.hist_list[tmp_cattype_dict[subcat][inttype]]
                tmp_hist = self.MakeHistPretty(
                    i_hist=hist_dict["hist"].Clone(),
                    # cat = hist_dict["cat"],
                    model=whichmodel,
                    cat=cat,
                    inttype=hist_dict["inttype"],
                    sample=hist_dict["sample"],
                )
                if do_catcombo:
                    tmp_hist.SetName(tmp_hist.GetName().replace(subcat, cat))

                # The outdicts are keyed differently for types and cats
                if dotypes:
                    # Each cat gets indexed up by 10, in order of the requested cats order
                    key = inttype + 10 * catgroup.index(cat)
                else:
                    key = cat
                # If tmp_dict already has a hist, add it to the existing one. Otherwise, put current hist at this key
                if key in tmp_dict:
                    if not do_catcombo:
                        print(
                            "ERROR catcombo is not requested but already have hist at key %s"
                            % (key)
                        )
                        print("existing hist:")
                        tmp_dict[key].Print()
                        print("current hist:")
                        tmp_hist.Print()
                        sys.exit(1)
                    tmp_dict[key].Add(tmp_hist)
                else:
                    tmp_dict[key] = tmp_hist.Clone()
        return tmp_dict, key

    def GetParticleHistDict(self, i_hist_dict, whichvar="", model=""):
        """
        Project hists for the neutcands or proton score

        Args:
            i_hist_dict (dict): should be the same form as the entries to MakeHistDictListFromFile
            whichvar (str): needed for plotting stuff and the binning for the hyperdim
            modle (str): needed for make hist pretty of the mctot
        """
        varsplit = whichvar.split("_")
        full_part_hist_dict = {}
        for key in i_hist_dict:
            if key == "mctot":
                print("skipping mctot...........")
                continue
            tmp_hist = i_hist_dict[key].Clone()
            # Put all the hists into this dict
            tmp_dict = {}
            # If it's 1d, do projections
            if len(varsplit) == 1:
                print("found one var")
                for i in range(1, 11):
                    partkey = self.binpidnames[str(i)]
                    tmp_proj_name = "%s___%s" % (tmp_hist.GetName().replace("h2D", "h"), partkey)
                    tmp_pid_hist = tmp_hist.ProjectionX(tmp_proj_name, i, i)
                    tmp_dict[partkey] = tmp_pid_hist.Clone()
            # if it's 2d, get the hyperdim projections
            elif len(varsplit) == 2:
                print("found a hyperdim var", varsplit)
                myhyperdim = HyperDimLinearizer(self.mcpid_hdbinning[whichvar], 1)
                IncludeSysBool = False
                tmp_h2d_list = myhyperdim.Get2DMnvHistos(tmp_hist, IncludeSysBool)
                for i in range(1, 11):
                    partkey = self.binpidnames[str(i)]
                    tmp_proj_name = "%s___%s" % (tmp_hist.GetName().replace("hHD", "h2D"), partkey)
                    tmp_h2d_list[i].SetName(tmp_proj_name)
                    tmp_dict[partkey] = tmp_h2d_list[i].Clone()
            else:
                print("WARNING bad var not right length")
                print(varsplit)

            # This combines different particles that you wanna do (like both charged pions together)
            for combo_part in self.particlecombos:
                firstkey = self.particlecombos[combo_part][0]
                newname = tmp_dict[firstkey].GetName().replace(firstkey, combo_part)
                tmp_part_hist = tmp_dict[firstkey].Clone(newname)
                for part in self.particlecombos[combo_part]:
                    if part == firstkey:
                        continue
                    tmp_part_hist.Add(tmp_dict[part])
                tmp_part_hist = self.MakeHistPretty(
                    i_hist=tmp_part_hist, cat=key, particle=combo_part  # TODO
                )
                new_key = "%s_%s" % (combo_part, key)
                print(new_key)
                full_part_hist_dict[new_key] = tmp_part_hist

        print(i_hist_dict)
        print(full_part_hist_dict)
        i_hist_dict["mctot"].Print()
        firstkey = list(full_part_hist_dict.keys())[0]
        mctotname = full_part_hist_dict[firstkey].GetName()
        mctotname.replace(mctotname.split("___")[2], "mctot")
        mctotname.replace("___" + mctotname.split("___")[-1], "")
        tmp_mctot = full_part_hist_dict[firstkey].Clone(mctotname)
        for key in full_part_hist_dict:
            if key == firstkey:
                continue
            tmp_mctot.Add(full_part_hist_dict[key])
        tmp_mctot = self.MakeHistPretty(i_hist=tmp_mctot, cat="mctot", inttype=0, model=model)
        full_part_hist_dict["mctot"] = tmp_mctot

        return full_part_hist_dict

    def MakeInputHistDict(
        self,
        whichmodel,
        whichsample,
        whichvar,
        whichstage,
        dodatatuned="untuned",
        domctuned="untuned",
        catgroup=[],
        dotypes=False,
        whichstudyinfo={},
    ):
        if len(catgroup) == 0:
            if dotypes:
                catgroup = self.sigbkgcatgroup
            else:
                catgroup = self.normalcatgroup

        tmp_catgroup = []
        stagecats = self.stages_dict[whichstage]["cats"]
        for cat in catgroup:
            if "signal" in stagecats and cat in self.signalcats:
                tmp_catgroup.append(cat)
            if "background" in stagecats and cat in self.backgroundcats:
                tmp_catgroup.append(cat)
        out_input_dict = {}
        if whichstage in self.datastages_dict:
            data_stage = self.datastages_dict[whichstage]
            print(
                ">>>>>>>>>>>>>>MakeInputHistDict for Data:",
                whichmodel,
                whichsample,
                whichvar,
                whichstage,
                data_stage,
                dodatatuned,
                whichstudyinfo,
            )
            data_dict = self.MakeInputDataHistDict(
                whichmodel=whichmodel,
                whichsample=whichsample,
                whichvar=whichvar,
                whichstage=data_stage,
                dotuned=dodatatuned,
                whichstudyinfo=whichstudyinfo,
            )
            if len(data_dict) != 0:
                out_input_dict["data"] = data_dict
            else:
                print("PlotFactory.MakeInputHistDict:\t WARNING could not find data hists")
        if whichstage in self.mcstages_dict:
            mc_stage = self.mcstages_dict[whichstage]
            print(
                ">>>>>>>>>>>>>>>>MakeInputHistDict for MC:",
                whichmodel,
                whichsample,
                whichvar,
                whichstage,
                mc_stage,
                domctuned,
                tmp_catgroup,
                dotypes,
                whichstudyinfo,
            )
            mc_dict = self.MakeInputMCHistDict(
                whichmodel=whichmodel,
                whichsample=whichsample,
                whichvar=whichvar,
                whichstage=mc_stage,
                dotuned=domctuned,
                catgroup=tmp_catgroup,
                dotypes=dotypes,
                whichstudyinfo=whichstudyinfo,
            )
            if len(mc_dict) != 0:
                out_input_dict["mc"] = mc_dict
            else:
                print("PlotFactory.MakeInputHistDict:\t WARNING could not find mc hists")
        # TODO modelcomp
        return out_input_dict

    def MakePlotHist(
        self,
        whichmodel,
        whichsample,
        whichvar,
        whichstage,
        whichstudyinfo,
        dodatatuned="tuned",
        domctuned="untuned",
        catgroupname="",
        dotypes=False,
    ):
        tmp_catgroupname = catgroupname
        if catgroupname == "":
            tmp_catgroupname = "normal"
            if dotypes:
                tmp_catgroupname = "sigbkg"
        catgroup = []
        stagecats = self.stages_dict[whichstage]["cats"]
        for cat in self.catgroups[tmp_catgroupname]:
            if "signal" in stagecats and cat in self.signalcats:
                catgroup.append(cat)
            if "background" in stagecats and cat in self.backgroundcats:
                catgroup.append(cat)
        if len(catgroup) < 1 and not dotypes:
            print("bad catgroup", catgroup)
            return False

        input_dict = self.MakeInputHistDict(
            whichmodel=whichmodel,
            whichsample=whichsample,
            whichvar=whichvar,
            whichstage=whichstage,
            dodatatuned=dodatatuned,
            domctuned=domctuned,
            catgroup=catgroup,
            dotypes=dotypes,
            whichstudyinfo=whichstudyinfo,
        )
        if whichstage in self.datastages_dict and "data" not in input_dict:
            return False
        if whichstage in self.mcstages_dict and "mc" not in input_dict:
            return False

        dim = "1d"
        for datamc in input_dict:
            # print("found %s"%datamc)
            for key in input_dict[datamc]:
                # print("found %s"%key)
                if type(input_dict[datamc][key]) in [
                    type(MnvH1D()),
                    type(TH1D()),
                ]:
                    dim = "1d"
                elif type(input_dict[datamc][key]) in [
                    type(MnvH2D()),
                    type(TH2D()),
                ]:
                    dim = "2d"
                else:
                    print("PlotFactory.MakePlotHist: \tERROR: hists aren't hist in this dict")
                    sys.exit(1)
        sample_title = self.samplenames[whichsample]
        stage_title = self.stages_dict[whichstage]["title"]

        tmp_title = "%s %s" % (stage_title, sample_title)
        varinfo_dict = self.master_varinfo_dict[whichvar]
        varinfo_dict["title"] = tmp_title
        cattypetag = "cats"
        if dotypes:
            cattypetag = "types"

        tmp_baseoutname = "{model}_{sample}_{stage}_{var}_D{datatune}_MC{mctune}_{cattype}_catgroup{catgroup}".format(
            model=whichmodel,
            sample=whichsample,
            stage=whichstage,
            var=whichvar,
            datatune=dodatatuned,
            mctune=domctuned,
            cattype=cattypetag,
            catgroup=catgroupname,
        )
        varinfo_dict["baseoutname"] = tmp_baseoutname
        # TODO this might not do anything in the plothist
        base_dos = ["hist", "ratio"]
        if "do" in self.stages_dict[whichstage]:
            base_dos = self.stages_dict[whichstage]["do"]
        if "do" in self.master_varinfo_dict[whichvar]:
            base_dos = self.master_varinfo_dict[whichvar]["do"]
        varinfo_dict["do"] = base_dos

        if dim == "2d":
            tmp_plothist = PlotHist2D(
                i_hist_dict=input_dict,
                title="",
                i_varinfo_dict=varinfo_dict,
                opts=["maxpad"],
            )
            for proj in ["x", "y"]:
                tmp_plothist.DrawHistsOnGridCanvas(axis=proj)
                tmp_plothist.DrawRatiosOnGridCanvas(axis=proj)
            # tmp_plothist.DrawPanelsOnGridCanvas_old(do_ratio=False)
            # tmp_plothist.DrawPanelsOnGridCanvas_old(do_ratio=True)
        else:  # if dim == "1d":
            tmp_plothist = PlotHist1D(
                i_hist_dict=input_dict,
                title="",
                i_varinfo_dict=varinfo_dict,
                opts=[],
            )
            tmp_plothist.DrawHistsAndRatioOnCanvas()
        return tmp_plothist

    def MakeAllPlotHists(self):
        plothist_list = []
        for model in self.modelstodo:
            for study in self.studiestodo:
                for sample in self.samplestodo:
                    for var in self.varstodo:
                        for stage in self.stagestodo:
                            for tunecombo in self.stagetuning_dict[stage]:
                                dodatatuned = "untuned"
                                if "data" in tunecombo:
                                    dodatatuned = tunecombo["data"]
                                domctuned = "untuned"
                                if "mc" in tunecombo:
                                    domctuned = tunecombo["mc"]
                                for catgroupname in self.catgroupstodo:
                                    plothist = self.MakePlotHist(
                                        whichmodel=model,
                                        whichsample=sample,
                                        whichvar=var,
                                        whichstage=stage,
                                        dodatatuned=dodatatuned,
                                        domctuned=domctuned,
                                        catgroupname=catgroupname,
                                        dotypes=False,
                                        whichstudyinfo=study,
                                    )
                                    if plothist:
                                        plothist_list.append(plothist)
                                for catgroupname in self.typecatgroupstodo:
                                    plothist = self.MakePlotHist(
                                        whichmodel=model,
                                        whichsample=sample,
                                        whichvar=var,
                                        whichstage=stage,
                                        dodatatuned=dodatatuned,
                                        domctuned=domctuned,
                                        catgroupname=catgroupname,
                                        dotypes=True,
                                        whichstudyinfo=study,
                                    )
                                    if plothist:
                                        plothist_list.append(plothist)
        self.plothist_list = plothist_list

    # TODO
    def FixHyperDParticleStacks(self):
        """
        This is meant to take stack hists like blob histograms and
        """
        return

    # TODO
    def MakeHistPretty(
        self,
        i_hist,
        cat="data",
        inttype=0,
        modelcomp=False,
        datacomp=False,
        sample="",
        model="",
        particle="",
    ):
        """
        Make a hists pretty based on what they are. It will directly
        change hists inside the member hist dicts

        Args:
            opts (list of str): options
        Returns:
            None
        """
        color = self.catscolors[cat]
        if inttype != 0:
            color = self.typescolors[inttype]

        linewidth = self.line_width_1d
        markersize = self.data_marker_size_1d
        # enderrorsize = self.end_error_size_1d  # TODO, this is set externally to gPad
        if type(i_hist) in [type(TH2D()), type(MnvH2D())]:
            linewidth = self.line_width_2d
            markersize = self.data_marker_size_2d
            # enderrorsize = self.end_error_size_2d

        hist = i_hist.Clone()

        # If it's data, do data things and return
        if cat == "data":
            hist.SetLineColor(color)
            hist.SetMarkerColor(color)
            hist.SetLineWidth(linewidth)
            # hist.SetFillColor(0)
            hist.SetFillStyle(0)
            hist.SetMarkerSize(markersize)
            hist.SetMarkerStyle(20)
            if not datacomp:
                hist.SetTitle("Data")
            elif model != "":
                tmp_modeltitle = model
                if "modelinfo_config" in self:
                    if model in self.modelinfo_config:
                        tmp_modeltitle = self.modelinfo_config[model]["shortname"]
                hist.SetTitle("%s Data" % tmp_modeltitle)
            return hist
        # If it's MC, do mc things then return
        if inttype != 0:
            tmp_title = self.typesnames[inttype]
            # if inttype > 10:
            #     tmp_title = "Bkg-" + tmp_title
            if cat == "qelikenot":
                tmp_title = "Bkg-%s" % self.typesnames[inttype]
            elif cat in self.backgroundcats:
                cattitle = cat
                if cat in self.catnames:
                    cattitle = self.catnames[cat]
                tmp_title = "%s-%s" % (cattitle, self.typesnames[inttype])
            hist.SetTitle(tmp_title)
        elif cat == "mctot":
            tmp_title = "Total MC"
            if model != "":
                tmp_title = model
                if "modelinfo_config" in self:
                    if model in self.modelinfo_config:
                        tmp_title = self.modelinfo_config[model]["shortname"]
            hist.SetTitle(tmp_title)
        elif modelcomp:
            tmp_title = modelcomp
            if "modelinfo_config" in self:
                if model in self.modelinfo_config:
                    tmp_title = self.modelinfo_config[modelcomp]["shortname"]
            hist.SetTitle(tmp_title)
        else:
            tmp_title = cat
            if cat in self.catnames:
                tmp_title = self.catnames[cat]
            hist.SetTitle(tmp_title)
        if particle != "":
            tmp_title = particle
            if particle in self.particlenames:
                tmp_title = self.particlenames[particle]
            if cat == "qelikenot":
                tmp_title = "Bkg-%s" % self.particlenames[particle]
            hist.SetTitle(tmp_title)
            color = self.particlecolors[particle]

        hist.SetFillColor(color)
        hist.SetLineColor(ROOT.TColor.GetColorDark(color))
        hist.SetLineStyle(1)
        hist.SetLineWidth(linewidth)
        if cat in self.backgroundcats:
            hist.SetFillStyle(3244)
        elif cat in self.signalcats:
            hist.SetFillStyle(1001)
        elif cat == "mctot":
            hist.SetLineColor(color)
            hist.SetFillColorAlpha(color, self.band_alphalevel)
            hist.SetMarkerStyle(0)
            hist.SetFillStyle(0)
        else:
            hist.SetFillStyle(0)
        return hist

    # TODO
    def CopyHistStyle(self, target_hist, styleref_hist, opts=[]):
        """
        Handy helper to copy the style from one hist onto another

        Args:
            target_hist (TH1D, TH2D, MnvH1D, MnvH2D): the hist you want to apply the style to
            "styleref_hist (TH1D, TH2D, MnvH1D, MnvH2D): the hist you want to copy the style of

        Returns:
            out_hist (TH1D, TH2D, MnvH1D, MnvH2D): copy of target hist, you might need to replace the original wherever it was with this new hist
        """
        out_hist = target_hist.Clone()
        if "notcolor" in opts:
            print("")
        # if "to2d" in opts:
        #     # Make everything smaller
        # if "to1d" in opts:
        #     # Make everything bigger

        return out_hist

    # TODO
    def MakeLegends(self):
        """
        Make the various legends for each stage. TODO: May need individual helper functions for this e.g. types leg, cats leg, warping study leg

        Returns:
            None: assigns member legends
        """
        return


class PlotHist:
    canvas_counter = 0
    stack_counter = 0
    allhist_testtypes = [
        type(MnvH1D()),
        type(TH1D()),
        type(MnvH2D()),
        type(TH2D()),
        type(THStack()),
    ]

    # def __init__(self, i_hist_dict, title = "", do_pinkstat = False):
    @classmethod
    def increment_canvas(cls):
        cls.canvas_counter += 1

    @classmethod
    def increment_stack(cls):
        cls.stack_counter += 1

    def __init__(
        self,
        i_hist_dict,
        title="",
        i_varinfo_dict={},
        i_plotinfo_dict={},
        opts=[],
    ):
        if title != "":
            self.title = title

        # These can optionally get flipped using "opts"
        self.is_sigma = False
        self.is_panel = False
        self.do_pinkstat = False
        self.bkgfillstyle = 3244
        # Set up the opts
        self.opts = opts
        self.SetOpts()
        # preset all of these so you can check things later?
        self.varinfo_set = False
        self.x_info_set = False
        self.y_info_set = False
        self.xy_info_set = False
        # This sets all the info for the variables
        self.SetVarInfo(i_varinfo_dict)

        # self.SetPlotInfo(i_plotinfo_dict)
        # self.do_pinkstat = do_pinkstat

        # Look for data list, if only a hist, clone it and put it in a list
        if "data" in i_hist_dict:
            self.SetDataHists(i_hist_dict["data"])
        # If you have mc's take those in and put them in a dict
        if "mc" in i_hist_dict:
            self.SetMCHists(i_hist_dict["mc"])
        # Same for misc
        if "misc" in i_hist_dict:
            self.SetMiscHists(i_hist_dict["misc"])

        # Clone a ref hist if it's there
        self.FindAndSetRefHist(i_hist_dict)
        # Make all the ratios TODO: does this need to be in the parent?
        # self.SetRatioHists()

        self.my_mnvplt = MnvPlotter(8)
        self.SetChi2Dicts()

    def __contains__(self, attribute_name):
        """
        Helper to check if something is stored in this. Allows you to do:
            if <str of attr name> in self:
        """
        return hasattr(self, attribute_name)

    def CheckBins(self, i_hist_dict):
        # Get the number of x and y bins in these hists and check they are all the same, useful for doing things later
        first = True
        n_xbins = 0
        n_ybins = 0
        for a_key in i_hist_dict:
            for b_key in i_hist_dict[a_key]:
                tmp_n_xbins = i_hist_dict[a_key][b_key].GetNbinsX()
                tmp_n_ybins = i_hist_dict[a_key][b_key].GetNbinsY()
                if not first:
                    if tmp_n_xbins != n_xbins:
                        print(
                            "PlotHist.CheckBins \t ERROR: input hists have different number of x bins"
                        )
                        sys.exit(1)
                    elif tmp_n_ybins != n_ybins:
                        print(
                            "PlotHist.CheckBins \t ERROR: input hists have different number of y bins"
                        )
                        sys.exit(1)
                    else:
                        continue
                n_xbins = tmp_n_xbins
                n_ybins = tmp_n_ybins
                first = False
        self.n_xbins = n_xbins
        self.n_ybins = n_ybins

    def SetOpts(self):
        if "opts" not in self:
            return
        elif len(self.opts) == 0:
            return
        if "issigma" in self.opts:
            self.is_sigma = True
        if "ispanel" in self.opts:
            self.is_panel == True
        if "dopinkstat" in self.opts:
            self.do_pinkstat = True
        if "datamisc" in self.opts:
            self.misc_is_data = True
        if "mcmisc" in self.opts:
            self.misc_is_mc = True

    def SetVarInfo(self, i_varinfo_dict, vert_shortittle="Counts"):
        """
        Sets a bunch of things used for titles n such

        Args:
            i_varinfo_dict (dict): dict with info on x, y variables
            vert_shorttitle (str): title for vertical axis. if "sigma" is in the name, it will make the cross section one
        """
        self.varinfo_dict = i_varinfo_dict
        self.vert_shortittle = vert_shortittle

        if "title" in i_varinfo_dict:
            self.title = i_varinfo_dict["title"]

        if "baseoutname" in i_varinfo_dict:
            self.base_outname = i_varinfo_dict["baseoutname"]

        self.draw_chi2 = False
        self.draw_norm = False
        self.draw_datapot = False
        self.draw_prelim = False
        self.draw_binrange = False
        self.draw_multip = False
        if "texts" in i_varinfo_dict:
            if "chi2" in i_varinfo_dict["texts"]:
                # Can be "syst", "statonly", "dataerrormat"
                self.draw_chi2 = True
                self.chi2_texttodo = i_varinfo_dict["texts"]["chi2"]
            if "norm" in i_varinfo_dict["texts"]:
                self.draw_norm = True
                # self.norm_texttodo = i_varinfo_dict["texts"]["norm"]
            if "datapot" in i_varinfo_dict["texts"]:
                self.draw_datapot = False
            if "prelim" in i_varinfo_dict["texts"]:
                self.draw_prelim = True
                self.prelim_texttodo = i_varinfo_dict["texts"]["prelim"]
            if "binrange" in i_varinfo_dict["texts"]:
                self.draw_binrange = True
            if "multip" in i_varinfo_dict:
                self.draw_multip = True

        self.signals = [
            "qelike",
            "qelike_proton",
            "qelike_neutron",
            1,
            2,
            3,
            4,
            8,
        ]
        self.backgrounds = [
            "qelikenot",
            "chargedpion",
            "neutralpion",
            "other",
            "multipion",
            "other_np",
            11,
            12,
            13,
            14,
            18,
        ]
        if "signals" in i_varinfo_dict:
            self.signals = i_varinfo_dict["signals"]
        if "backgrounds" in i_varinfo_dict:
            self.signals = i_varinfo_dict["backgrounds"]

        if "x" in i_varinfo_dict:
            self.x_info_set = True
            self.x_shortname = i_varinfo_dict["x"]["shortname"]
            self.x_shorttitle = i_varinfo_dict["x"]["shorttitle"]
            self.x_longtitle = i_varinfo_dict["x"]["longtitle"]
            self.x_units = i_varinfo_dict["x"]["units"]
            self.x_logx = i_varinfo_dict["x"]["logx"]
            self.x_logy = i_varinfo_dict["x"]["logy"]

            x_title = self.x_shorttitle
            x_vert_title = vert_shortittle
            if self.x_units != "":
                x_title += " #lower[-0.25]{#scale[0.6]{[%s]}}" % (self.x_units)
                x_vert_title += " / %s" % (self.x_units)
            if "sigma" in vert_shortittle or self.is_sigma:
                self.is_sigma = True
                if "issigma" not in self.opts:
                    self.opts.append("issigma")
                x_vert_title = (
                    "d#it{#sigma}/^{}d#it{%s}#lower[-0.15]{#scale[0.7]{ [cm^{2}/^{}%s/^{}Nucleon]}}"
                    % (
                        self.x_shorttitle,
                        self.x_units,
                    )
                )
            self.x_title = x_title
            self.x_vert_title = x_vert_title

        if "y" in i_varinfo_dict:
            self.y_info_set = True
            self.y_shortname = i_varinfo_dict["y"]["shortname"]
            self.y_shorttitle = i_varinfo_dict["y"]["shorttitle"]
            self.y_longtitle = i_varinfo_dict["y"]["longtitle"]
            self.y_units = i_varinfo_dict["y"]["units"]
            self.y_logx = i_varinfo_dict["y"]["logx"]
            self.y_logy = i_varinfo_dict["y"]["logy"]

            y_title = self.y_shorttitle
            y_vert_title = self.vert_shortittle
            if self.y_units != "":
                y_title += " #lower[-0.25]{#scale[0.6]{[%s]}}" % (self.y_units)
                y_vert_title += " / [%s]" % (self.y_units)
            if "sigma" in vert_shortittle or self.is_sigma:
                self.is_sigma = True
                if "issigma" not in self.opts:
                    self.opts.append("issigma")
                y_vert_title = (
                    "d#it{#sigma}/^{}d#it{%s}#lower[-0.15]{#scale[0.7]{ [cm^{2}/^{}%s/^{}Nucleon]}}"
                    % (
                        self.y_shorttitle,
                        self.y_units,
                    )
                )
            self.y_title = y_title
            self.y_vert_title = y_vert_title

        if self.x_info_set and self.y_info_set:
            self.xy_info_set = True
            xy_vert_title = vert_shortittle
            if self.x_units != "":
                xy_vert_title += " / %s" % (self.x_units)
            if self.y_units != "":
                xy_vert_title += " / %s" % (self.y_units)
            if "sigma" in vert_shortittle or self.is_sigma:
                self.is_sigma = True
                if "issigma" not in self.opts:
                    self.opts.append("issigma")
                xy_vert_title = (
                    "d^{2}#it{#sigma}/^{}d#it{%s}d#it{%s}#lower[-0.15]{#scale[0.7]{ [cm^{2}/%s/%s/Nucleon]}}"
                    % (
                        self.x_shorttitle,
                        self.y_shorttitle,
                        self.x_units,
                        self.y_units,
                    )
                )
            self.xy_vert_title = xy_vert_title

    def SetDummyHist(self, i_hist, reset=False):
        if "dummy_hist" in self:
            return
        self.axis_ndivs = 504
        self.axislabel_size = 0.05

        dummy_hist = i_hist.Clone("dummy_hist")

        dummy_hist.GetXaxis().SetNdivisions(self.axis_ndivs)
        dummy_hist.GetXaxis().SetLabelSize(self.axislabel_size)
        dummy_hist.GetXaxis().CenterTitle()

        dummy_hist.GetYaxis().SetNdivisions(self.axis_ndivs)
        dummy_hist.GetYaxis().SetLabelSize(self.axislabel_size)
        dummy_hist.GetYaxis().CenterTitle()

        dummy_hist.SetFillColor(0)
        dummy_hist.SetFillStyle(0)
        if "title" in self:
            dummy_hist.SetTitle(self.title)
        # dummy_hist.Reset("ICESM")
        self.dummy_hist = dummy_hist

    def SetDummyRatioHist(self, i_hist, reset=False):
        if "dummy_ratio_hist" in self:
            return
        # TODO check if these are the right ones
        axis_ndivs = 504
        axislabel_size = 0.05

        dummy_ratio_hist = i_hist.Clone("dummy_ratio_hist")

        # dummy_ratio_hist.GetXaxis().SetNdivisions(axis_ndivs)
        # dummy_ratio_hist.GetXaxis().SetLabelSize(axislabel_size)
        # dummy_ratio_hist.GetXaxis().CenterTitle()

        # dummy_ratio_hist.GetYaxis().SetNdivisions(axis_ndivs)
        # dummy_ratio_hist.GetYaxis().SetLabelSize(axislabel_size)
        # dummy_ratio_hist.GetYaxis().CenterTitle()

        dummy_ratio_hist.SetFillColor(0)
        dummy_ratio_hist.SetFillStyle(0)
        # dummy_ratio_hist.Reset("ICESM")
        self.dummy_ratio_hist = dummy_ratio_hist

    def SetDataHists(self, i_data_hist_dict):
        """
        Set up all the data hists, including stat and systematics

        Args:
            i_data_hist_dict (dict of hists): should be like i_hist_dict["data"] in normal plothist
        """

        data_mnv_dict = {}
        for key in i_data_hist_dict:
            data_mnv_dict[key] = i_data_hist_dict[key].Clone()

        for key in data_mnv_dict:
            if key in ["ref", "refhist", "ref_hist"]:
                self.ref_hist = i_data_hist_dict[key].Clone("ref_hist_data")
                self.ref_histtype = "data"
                data_mnv_dict.pop(key)
        self.data_mnv_dict = data_mnv_dict
        for key in data_mnv_dict:
            tmp_hist = data_mnv_dict[key].Clone()
            if "hist_testtypes" in self:
                if type(tmp_hist) not in self.hist_testtypes:
                    print("PlotHist.__init__ \t ERROR: data has mismatched type")
                    print(tmp_hist.GetName())
                    print(type(tmp_hist))
                    sys.exit(1)
            else:
                if type(tmp_hist) in [type(MnvH1D()), type(TH1D())]:
                    self.hist_testtypes = [type(MnvH1D()), type(TH1D())]
                elif type(tmp_hist) in [type(MnvH2D()), type(TH2D())]:
                    self.hist_testtypes = [type(MnvH2D()), type(TH2D())]

        data_syst_dict = {}
        data_stat_dict = {}
        for key in data_mnv_dict:
            tmp_hist = data_mnv_dict[key].Clone()
            data_syst_dict[key], data_stat_dict[key] = self.GetDataSystAndStat(
                i_data_hist=tmp_hist
            )
        self.data_syst_dict = data_syst_dict
        self.data_stat_dict = data_stat_dict

        if "dummy_hist" not in self:
            for key in self.data_mnv_dict:
                self.SetDummyHist(self.data_mnv_dict[key].Clone("dummy_hist"))
                break

    def SetMCHists(self, i_mc_hist_dict):
        """
        Set up all the MC hists, including mctot and cv and bands. It will build an mctot if you don't have one, but be weary it might not have the right errors

        Args:
            i_mc_hist_dict (dict of hists): should be like i_hist_dict["mc"] in normal plothist
        """

        mc_mnv_dict = {}
        # Loop over all of them, assign mctot separately
        if "mctot" in i_mc_hist_dict:
            self.mctot_mnv = i_mc_hist_dict["mctot"].Clone()
        for key in i_mc_hist_dict:
            if key == "mctot":
                continue
            if key in ["ref", "refhist", "ref_hist"] and "ref_hist" not in self:
                self.ref_hist = i_mc_hist_dict[key].Clone("ref_hist_mc")
                self.ref_histtype = "mc"
                continue
            mc_mnv_dict[key] = i_mc_hist_dict[key].Clone()
        self.mc_mnv_dict = mc_mnv_dict
        if len(mc_mnv_dict) != 0:
            test_mctot = mc_mnv_dict[list(mc_mnv_dict.keys())[0]].Clone("test_mctot")
            first_mc = True
            for key in mc_mnv_dict:
                if first_mc:
                    # test_mctot = mc_mnv_dict[key].Clone(mc_mnv_dict[key].GetName().replace(key, "test_mctot"))
                    # test_mctot = mc_mnv_dict[key].Clone()
                    first_mc = False
                    continue
                test_mctot.Add(mc_mnv_dict[key].Clone())
            # print("done copying mc")

            # Make sure your test mctot matches mctot
            if "mctot_mnv" in self:
                # if self.mctot_mnv.GetMaximum() != test_mctot.GetMaximum():
                # This could be done more precisely using integral, not an exact equal bc machine precision can mess with things here...
                if (
                    self.mctot_mnv.GetMaximum() - test_mctot.GetMaximum()
                    > self.mctot_mnv.GetMaximum() * 0.0001
                ):
                    print(
                        "PlotHist.__init__ \t ERROR: mctot doesn't match the sum of the mc's. exiting..."
                    )
                    for key in mc_mnv_dict:
                        mc_mnv_dict[key].Print()
                    self.mctot_mnv.Print()
                    test_mctot.Print()
                    canvas = TCanvas()
                    canvas.Draw()
                    test_ratio = test_mctot.Clone()
                    test_ratio.Divide(test_ratio, self.mctot_mnv, 1.0, 1.0)
                    tot_ratio = self.mctot_mnv.Clone()
                    tot_ratio.Divide(self.mctot_mnv, self.mctot_mnv, 1.0, 1.0)
                    tot_ratio.SetLineColor(ROOT.kRed)
                    test_ratio.SetLineColor(ROOT.kBlue)
                    tot_ratio.Draw("hist")
                    test_ratio.Draw("hist same")
                    canvas.Print("bad.pdf")
                    sys.exit(1)
            else:
                print("PlotHist: \tBuilding mctot for you...")
                self.mctot_mnv = test_mctot.Clone(
                    test_mctot.GetName().replace("test_mctot", "mctot")
                )
        # This gets the bands useful for plotting TODO: move this to when you need it bc this takes forever for 2D when you have a lot of systs
        # self.mctot_cv, self.mctot_band = self.GetMCCVAndBand(self.mctot_mnv)

        # Check that it matches the test type or use this as the baseline for the test types
        if "hist_testtypes" in self:
            if type(self.mctot_mnv) not in self.hist_testtypes:
                print("PlotHist.__init__ \t ERROR: mc has mismatched type")
                print(type(self.mctot_mnv))
                print(self.mctot_mnv.GetName())
                sys.exit(1)
        else:
            if type(self.mctot_mnv) in [type(MnvH1D()), type(TH1D())]:
                self.hist_testtypes = [type(MnvH1D()), type(TH1D())]
            elif type(self.mctot_mnv) in [type(MnvH2D()), type(TH2D())]:
                self.hist_testtypes = [type(MnvH2D()), type(TH2D())]
        if "dummy_hist" not in self:
            self.SetDummyHist(self.mctot_mnv.Clone("dummy_hist"))
            # for key in self.mc_mnv_dict:
            #     self.SetDummyHist(self.mc_mnv_dict[key].Clone("dummy_hist"))
            #     break

    def SetMiscHists(self, i_misc_hist_dict):
        misc_mnv_dict = {}
        for key in i_misc_hist_dict:
            tmp_hist = i_misc_hist_dict[key].Clone()
            if "hist_testtypes" in self:
                if type(tmp_hist) not in self.hist_testtypes:
                    print("PlotHist.__init__ \t ERROR: misc has mismatched type")
                    print(tmp_hist.GetName())
                    print(type(tmp_hist))
                    sys.exit(1)
            else:
                if type(tmp_hist) in [type(MnvH1D()), type(TH1D())]:
                    self.hist_testtypes = [type(MnvH1D()), type(TH1D())]
                elif type(tmp_hist) in [type(MnvH2D()), type(TH2D())]:
                    self.hist_testtypes = [type(MnvH2D()), type(TH2D())]
            misc_mnv_dict[key] = tmp_hist
        self.misc_mnv_dict = misc_mnv_dict

        if "dummy_hist" not in self:
            for key in self.misc_mnv_dict:
                self.SetDummyHist(self.misc_mnv_dict[key].Clone("dummy_hist"))
                break

    def SetChi2Dicts(self, do_printout=False, do_writetofile=False):
        """
        Find chi2s for various hists and set member dicts sorting them. Optionally print out to terminal and/or to a file

        Args:
            do_printout (bool): Print results to out
            do_writetofile (bool): write values to a file # TODO
        """
        if "data_mnv_dict" in self and "mctot_mnv" in self:
            datamc_chi2_dict = {}
            key_len = len("type")
            chi2_len = len("chi2")
            ndf_len = len("ndf")
            for key in self.data_mnv_dict:
                if key not in datamc_chi2_dict:
                    datamc_chi2_dict[key] = {}
                syst_chi2, syst_ndf = self.GetChi2(
                    i_data_hist=self.data_mnv_dict[key],
                    i_mc_hist=self.mctot_mnv,
                    inclsyst=True,
                    statonly=False,
                    useDataErrorMatrix=False,
                )
                datamc_chi2_dict[key]["syst"] = {
                    "chi2": syst_chi2,
                    "ndf": syst_ndf,
                }
                stat_chi2, stat_ndf = self.GetChi2(
                    i_data_hist=self.data_mnv_dict[key],
                    i_mc_hist=self.mctot_mnv,
                    inclsyst=False,
                    statonly=True,
                    useDataErrorMatrix=False,
                )
                datamc_chi2_dict[key]["stat"] = {
                    "chi2": stat_chi2,
                    "ndf": stat_ndf,
                }
                dataerrormat_chi2, dataerrormat_ndf = self.GetChi2(
                    i_data_hist=self.data_mnv_dict[key],
                    i_mc_hist=self.mctot_mnv,
                    inclsyst=True,
                    statonly=False,
                    useDataErrorMatrix=True,
                )
                if dataerrormat_chi2 == stat_chi2:
                    if do_printout:
                        print(
                            "PlotHist.SetChi2Dicts:\tdataerrormatrix chi2 is same as statonly. This is probably an event rate hist. Setting to the syst chi2."
                        )
                        self.data_mnv_dict[key].Print()
                    dataerrormat_chi2 = syst_chi2
                datamc_chi2_dict[key]["dataerrormat"] = {
                    "chi2": dataerrormat_chi2,
                    "ndf": dataerrormat_ndf,
                }

                tmp_key_len = max([len(typekey) for typekey in datamc_chi2_dict[key]])
                key_len = max(key_len, tmp_key_len)
                tmp_chi2_len = max(
                    [
                        len("%.02f" % datamc_chi2_dict[key][typekey]["chi2"])
                        for typekey in datamc_chi2_dict[key]
                    ]
                )
                chi2_len = max(chi2_len, tmp_chi2_len)
                tmp_ndf_len = max(
                    [
                        len("%d" % datamc_chi2_dict[key][typekey]["ndf"])
                        for typekey in datamc_chi2_dict[key]
                    ]
                )
                ndf_len = max(ndf_len, tmp_ndf_len)
            self.datamc_chi2_dict = datamc_chi2_dict
            if do_printout:
                f = "\t{0:>%d}\t{1:>%d}\t{2:>%d}" % (key_len, chi2_len, ndf_len)
                print(">>>> DATA MC CHI2 DICT:")
                for datakey in datamc_chi2_dict:
                    print("Data:%s" % datakey)
                    print(f.format("type", "chi2", "ndf"))
                    for key in datamc_chi2_dict[datakey]:
                        tmp_chi2 = "%.02f" % datamc_chi2_dict[datakey][key]["chi2"]
                        tmp_ndf = "%d" % datamc_chi2_dict[datakey][key]["ndf"]
                        print(f.format(key, tmp_chi2, tmp_ndf))
        if "data_mnv_dict" in self and "misc_mnv" in self:
            datamisc_chi2_dict = {}
            key_len = len("type")
            chi2_len = len("chi2")
            ndf_len = len("ndf")

            for datakey in self.data_mnv_dict:
                datamisc_chi2_dict[datakey] = {}
                for misckey in self.misc_mnv_dict:
                    datamisc_chi2_dict[datakey][misckey] = {}
                    syst_chi2, syst_ndf = self.GetChi2(
                        i_data_hist=self.data_mnv_dict[key],
                        i_mc_hist=self.mctot_mnv,
                        inclsyst=True,
                        statonly=False,
                        useDataErrorMatrix=False,
                    )
                    datamisc_chi2_dict[datakey][misckey]["syst"] = {
                        "chi2": syst_chi2,
                        "ndf": syst_ndf,
                    }
                    (
                        dataerrormat_chi2,
                        dataerrormat_ndf,
                    ) = self.GetChi2(
                        i_data_hist=self.data_mnv_dict[key],
                        i_mc_hist=self.mctot_mnv,
                        inclsyst=True,
                        statonly=False,
                        useDataErrorMatrix=True,
                    )
                    datamisc_chi2_dict[datakey][misckey]["dataerrormat"] = {
                        "chi2": dataerrormat_chi2,
                        "ndf": dataerrormat_ndf,
                    }
                    stat_chi2, stat_ndf = self.GetChi2(
                        i_data_hist=self.data_mnv_dict[key],
                        i_mc_hist=self.mctot_mnv,
                        inclsyst=False,
                        statonly=True,
                        useDataErrorMatrix=False,
                    )
                    datamisc_chi2_dict[datakey][misckey]["stat"] = {
                        "chi2": stat_chi2,
                        "ndf": stat_ndf,
                    }
                    tmp_key_len = max([len(typekey) for typekey in datamc_chi2_dict[key]])
                    key_len = max(key_len, tmp_key_len)
                    tmp_chi2_len = max(
                        [
                            len("%.02f" % datamc_chi2_dict[key][typekey]["chi2"])
                            for typekey in datamc_chi2_dict[key]
                        ]
                    )
                    chi2_len = max(chi2_len, tmp_chi2_len)
                    tmp_ndf_len = max(
                        [
                            len("%d" % datamc_chi2_dict[key][typekey]["ndf"])
                            for typekey in datamc_chi2_dict[key]
                        ]
                    )
                    ndf_len = max(ndf_len, tmp_ndf_len)
            if do_printout:
                print(">>>> DATA MODELCOMP CHI2 DICT:")
                f = "\t{0:>%d}\t{1:>%d}\t{2:>%d}" % (key_len, chi2_len, ndf_len)
                for datakey in datamc_chi2_dict:
                    for misckey in datamc_chi2_dict[datakey]:
                        print("Data:%s, Model:%s" % (datakey, misckey))
                        print(f.format("type", "chi2", "ndf"))
                        for key in datamc_chi2_dict[datakey][misckey]:
                            tmp_chi2 = datamc_chi2_dict[datakey][key]["chi2"]
                            tmp_ndf = datamc_chi2_dict[datakey][key]["ndf"]
                            print(f.format(key, tmp_chi2, tmp_ndf))

            self.datamisc_chi2_dict = datamisc_chi2_dict
            print(datamisc_chi2_dict)
        return

    def GetChi2(
        self,
        i_data_hist,
        i_mc_hist,
        inclsyst=True,
        statonly=True,
        useDataErrorMatrix=False,
    ):
        """
        Calculate the chi2

        Args:
            inclsyst (bool): set if you want syst. it will check if its available.
            statonly (bool): only include stat errors from hists. This is overridden if inclsyst is set and both hists have systematics.
            useDataErrorMatrix (bool): input for the mnvplotter chi2 calculation #TODO figure out if the data has error matrix

        Returns:
            chi2 (float): the chi2, default to 0
            ndf (int): the ndf, default to 0. This gets handled internally to the chi2 calculator w/o a return through c++ magic, so not sure if this will work in python
        """
        mnvtypes = [type(MnvH1D()), type(MnvH2D())]
        data_hist = i_data_hist.Clone()
        mc_hist = i_mc_hist.Clone()
        data_is_mnv = False
        mc_is_mnv = False
        tmp_inclsyst = inclsyst
        if type(data_hist) in [type(MnvH1D()), type(MnvH2D())]:
            data_is_mnv = True
        elif inclsyst:
            print(
                "PlotHist.GetChi2: \tWARNING asked for syst but DATA is not an mnv hist. Will only use stat errors"
            )
            # data_hist.Print()
            print(type(data_hist))
            tmp_inclsyst = False
        if type(mc_hist) in [type(MnvH1D()), type(MnvH2D())]:
            mc_is_mnv = True
        elif inclsyst:
            print(
                "PlotHist.GetChi2: \tWARNING asked for syst but MC is not an mnv hist. Will only use stat errors"
            )
            # mc_hist.Print()
            print(type(mc_hist))
            tmp_inclsyst = False
        inclsyst = tmp_inclsyst
        # This is needed for the chi2 function
        mcscale = ctypes.c_double(1.0)
        # These will get returned
        chi2 = 0.0
        ndf = ctypes.c_int(0)
        if not inclsyst:
            if data_is_mnv:
                if statonly:
                    data_hist = i_data_hist.GetCVHistoWithStatError()
                else:
                    print(
                        "PlotHist.GetChi2: \tWARNING using systematics as total error for DATA. This might behave weird"
                    )
                    data_hist = i_data_hist.GetCVHistoWithError()
            if mc_is_mnv:
                if statonly:
                    mc_hist = i_mc_hist.GetCVHistoWithStatError()
                else:
                    print(
                        "PlotHist.GetChi2: \tWARNING using systematics as total error for MC. This might behave weird"
                    )
                    mc_hist = i_mc_hist.GetCVHistoWithError()
            chi2 = self.my_mnvplt.Chi2DataMC(
                dataHist=data_hist, mcHist=mc_hist, ndf=ndf, mcScale=mcscale
            )
            return chi2, ndf.value
        else:
            chi2 = self.my_mnvplt.Chi2DataMC(
                dataHist=data_hist,
                mcHist=mc_hist,
                ndf=ndf,
                mcScale=mcscale,
                useDataErrorMatrix=useDataErrorMatrix,
                useOnlyShapeErrors=False,
                useModelStat=True,
            )
        return chi2, ndf.value

    # TODO
    def GetChi2Latex(self, text_size=0.05 * 0.85, chi2=0.0, ndf=0):
        """
        Make a TLatex with the chi2 for this hist. Defaults to returning the data to MCtot chi2.
        You can make it give you ndf, or chi2/ndf too.

        Args:
            whichchi2 (str): the chi2 do you want, will default to systematics (but you might get something different if systematics aren't there)
            whichstr (str):
        """
        chi2perndf = float(chi2) / float(ndf)

        font = 42
        textsize = 0.05 * 0.7
        textcolor = ROOT.kBlack

        chi2_str = "#it{#chi^{2}} = %.02f" % (chi2)
        chi2_latex = TLatex()
        chi2_latex.SetTitle(chi2_str)
        # chi2_latex.SetNDC()
        chi2_latex.SetTextFont(font)
        chi2_latex.SetTextSize(textsize)
        chi2_latex.SetTextColor(textcolor)

        ndf_str = "#it{ndf} = %s" % (str(ndf))
        ndf_latex = TLatex()
        ndf_latex.SetTitle(ndf_str)
        # ndf_latex.SetNDC()
        ndf_latex.SetTextFont(font)
        ndf_latex.SetTextSize(textsize)
        ndf_latex.SetTextColor(textcolor)

        chi2perndf_str = "#it{#chi^{2}}/#{ndf} = %.02f" % (chi2perndf)
        chi2perndf_latex = TLatex()
        chi2perndf_latex.SetTitle(chi2perndf_str)
        # chi2perndf_latex.SetNDC()
        chi2perndf_latex.SetTextFont(font)
        chi2perndf_latex.SetTextSize(textsize)
        chi2perndf_latex.SetTextColor(textcolor)
        return chi2_latex, ndf_latex, chi2perndf_latex

    def GetMultipLatex(self, text_size=0.03):
        """
        Make a latex for multiplier applied to the panel
        """
        if "multip_latex" in self:
            if "multip_string" in self:
                multip_latex.SetTitle(self.multip_string)
            self.multip_latex.SetTextSize(text_size)
            return self.multip_latex

        text_align = 33  # top right adjusted
        text_font = 52
        # text_size = 0.03
        multip_latex = ROOT.TLatex()
        multip_latex.SetTextAlign(text_align)
        multip_latex.SetNDC()
        multip_latex.SetTextFont(text_font)
        multip_latex.SetTextSize(text_size)
        if "multip_string" in self:
            multip_latex.SetTitle(self.multip_string)
        self.multip_latex = multip_latex
        # self.multip_is_drawn = False
        return multip_latex

    def GetRangeLatex(self, text_size=0.025):
        """
        Make a latex for the bin range of the panel
        """
        if "binrange_latex" in self:
            self.binrange_latex.SetTextSize(text_size)
            if "range_string" in self:
                binrange_latex.SetTitle(self.range_string)
            return self.binrange_latex
        text_align = 33  # top right adjusted
        text_font = 42
        # text_size = 0.025
        binrange_latex = ROOT.TLatex()
        binrange_latex.SetTextAlign(text_align)
        binrange_latex.SetNDC()
        binrange_latex.SetTextFont(text_font)
        binrange_latex.SetTextSize(text_size)
        if "range_string" in self:
            binrange_latex.SetTitle(self.range_string)
        self.binrange_latex = binrange_latex
        return binrange_latex

    # TODO
    def GetDataPOTLatex(self, text_size=0.05):
        """
        Make a TLatex with the data pot written on it. Defaults to 1.12x10^20
        """

        if "datapot_latex" in self:
            self.datapot_latex.SetTextSize(text_size)
            if "datapot_string" in self:
                datapot_latex.SetTitle(self.datapot_string)
            else:
                datapot_string = "#it{Data POT}: 1.12 #times 10^{21}"
                datapot_latex.SetTitle(datapot_string)
            return self.datapot_latex
        text_align = 33  # top right adjusted
        text_font = 42
        # text_size = 0.025
        datapot_latex = ROOT.TLatex()
        datapot_latex.SetTextAlign(text_align)
        datapot_latex.SetNDC()
        datapot_latex.SetTextFont(text_font)
        datapot_latex.SetTextSize(text_size)
        if "datapot_string" in self:
            datapot_latex.SetTitle(self.datapot_string)
        else:
            datapot_string = "#it{Data POT}: 1.12 #times 10^{21}"
            datapot_latex.SetTitle(datapot_string)
        self.datapot_latex = datapot_latex
        return datapot_latex

    # TODO
    def GetNormLatex(self, text_size=0.05):
        """
        Make a TLatex with the normalization used on it. Defaults to POT norm'd, but can do area
        norm or area norm by panel if doing those things.
        """
        if "norm_latex" in self:
            self.norm_latex.SetTextSize(text_size)
            norm_string = "#it{POT Normalized}"
            if "norm_string" in self:
                norm_string = self.norm_string
            elif "is_normdtodata" in self:
                if self.is_normdtodata:
                    norm_string = "#it{Data Area Normalized}"
            norm_latex.SetTitle(norm_string)
            return self.norm_latex

        text_align = 33  # top right adjusted
        text_font = 42
        # text_size = 0.025
        norm_latex = ROOT.TLatex()
        norm_latex.SetTextAlign(text_align)
        norm_latex.SetNDC()
        norm_latex.SetTextFont(text_font)
        norm_latex.SetTextSize(text_size)
        if "norm_string" in self:
            norm_latex.SetTitle(self.norm_string)
        elif "is_normdtodata" in self:
            if self.is_normdtodata:
                norm_string = "#it{Data Area Normalized}"
                norm_latex.SetTitle(norm_string)
        self.norm_latex = norm_latex
        return norm_latex

    # TODO
    def GetPrelimLatex(self, text_size=0.025, opts=[]):
        """
        Make a TLatex with the prelim. Defaults to MINERvA Work In Progress, but can set it to MINERvA Preliminary
        """
        if "prelim_latex" in self:
            self.prelim_latex.SetTextSize(text_size)
            return self.prelim_latex
        prelim_string = "MINER#it{^{}#nu}A Work In Progress"
        if "prelim" in self:
            if self.prelim == "WIP":
                prelim_string = "MINER#it{^{}#nu}A Work In Progress"
            if self.prelim == "preliminary":
                prelim_string = "MINER#it{^{}#nu}A Preliminary"
            else:
                prelim_string = ""
        text_font = 112
        text_color = ROOT.kRed + 1
        prelim_latex = ROOT.TLatex()
        prelim_latex.SetNDC()
        prelim_latex.SetTextColor(text_color)
        prelim_latex.SetTextFont(text_font)
        prelim_latex.SetTextSize(text_size)
        prelim_latex.SetTitle(prelim_string)
        self.prelim_latex = prelim_latex
        return self.prelim_latex

    # TODO
    def GetTextsDims(self):
        """
        Figure the dimensions of all the texts
        """
        return

    def FindAndSetRefHist(self, i_hist_dict):
        """
        Set up the reference hist. If you don't have one, set it to mctot or base data

        Args:
            i_hist_dict (dict dicts of hists): should be the whole i_hist_dict in normal plothist
        """
        if "ref" in i_hist_dict:
            self.ref_hist = i_hist_dict["ref"].Clone("ref_hist")
            self.ref_histtype = "mc"
        elif "mctot_mnv" in self:
            self.ref_hist = self.mctot_mnv.Clone("ref_hist_mc")
            self.ref_histtype = "mc"
        elif "data_mnv_dict" in self:
            if "base" in self.data_mnv_dict:
                self.ref_hist = self.data_mnv_dict["base"].Clone("ref_hist_mc")
                self.ref_histtype = "data"
            elif "data" in self.data_mnv_dict:
                self.ref_hist = self.data_mnv_dict["data"].Clone("ref_hist_data")
                self.ref_histtype = "data"

    def GetDataSystAndStat(self, i_data_hist):
        hist = i_data_hist.Clone()
        # hist = self.data_mnv_dict[key].Clone()
        data_syst = hist.GetCVHistoWithError()
        data_syst.SetMarkerColor(hist.GetMarkerColor())
        data_syst.SetLineWidth(hist.GetLineWidth())
        data_syst.SetLineColor(hist.GetLineColor())
        data_syst.SetMarkerSize(hist.GetMarkerSize())
        data_syst.SetMarkerStyle(hist.GetMarkerStyle())
        # data_syst_dict[key] = data_syst

        data_stat = hist.GetCVHistoWithStatError()
        data_stat.SetMarkerColor(hist.GetMarkerColor())
        # end_error_size
        data_stat.SetLineWidth(hist.GetLineWidth())
        data_stat.SetLineColor(hist.GetLineColor())
        if self.do_pinkstat:
            data_stat.SetLineWidth(4)
            band_alphalevel = 0.3
            data_stat.SetLineColorAlpha(ROOT.kPink, band_alphalevel)  # mnvh.GetLineColor())
            data_stat.SetFillColorAlpha(ROOT.kPink, band_alphalevel)
        data_stat.SetMarkerSize(0)
        data_stat.SetMarkerStyle(1)
        # data_stat_dict[key] = data_stat

        return data_syst, data_stat

    def GetMCCVAndBand(self, i_mc_hist):
        hist = i_mc_hist.Clone()
        if type(hist) in [type(MnvH1D()), type(MnvH2D())]:
            # print("getting histo with error")
            mc_cv = hist.GetCVHistoWithError(includeStat=True, cov_area_normalize=False)
            # mc_band = hist.GetCVHistoWithError(includeStat = True, cov_area_normalize = False)
            mc_band = mc_cv.Clone()
            # print("done getting histo with error")
        else:
            mc_cv = hist.Clone("mctot_cv")
            mc_band = hist.Clone("mctot_band")

        color = hist.GetLineColor()
        mc_cv.SetFillColor(0)
        mc_cv.SetFillStyle(0)
        mc_cv.SetLineColor(color)
        band_alphalevel = 0.3
        mc_band.SetFillStyle(1001)
        mc_band.SetLineColor(color)
        mc_band.SetFillColorAlpha(color, band_alphalevel)
        mc_band.SetMarkerStyle(0)

        mc_cv.SetTitle(hist.GetTitle())
        mc_band.SetTitle(hist.GetTitle())

        return mc_cv, mc_band

    def GetHistWithErrorMax(self, i_hist):
        """
        Get the maximum of the hist, including it's errors, so it will sit neatly in the pad

        Args:
            i_hist (MnvH1D, TH1D): hist you're finding max for
        Returns:
            maximum (float): max of 0.0, the regular GetMaximum call, or the max value including errors
        """
        hist = i_hist.Clone()
        if type(i_hist) in [type(MnvH1D()), type(MnvH2D())]:
            hist = i_hist.Clone().GetCVHistoWithError()
        hist_max = i_hist.GetMaximum()
        histanderror_max = 0.0
        if type(i_hist) != type(THStack()):
            histanderror_max = max(
                [
                    hist.GetBinContent(i) + hist.GetBinError(i)
                    for i in range(1, hist.GetNbinsX() + 1)
                ]
            )
        return max(0.0, hist_max, histanderror_max)

    def GetHistWithErrorMin(self, i_hist):
        """
        Same as GetHistWithErrorMax but for the minimum
        """
        hist = i_hist.Clone()
        if type(i_hist) in [type(MnvH1D()), type(MnvH2D())]:
            hist = i_hist.Clone().GetCVHistoWithError()
        hist_min = i_hist.GetMinimum()
        histanderror_min = 0.0
        if type(i_hist) != type(THStack()):
            histanderror_min = min(
                [
                    hist.GetBinContent(i) - hist.GetBinError(i)
                    for i in range(1, hist.GetNbinsX() + 1)
                ]
            )
        return max(0.0, hist_min, histanderror_min)

    def Scale(self, value=-1.0, opts=[], rootopts=""):
        """
        Scale all the hists in here by some value.

        Args:
            value (float): by a user set value, defaults to -1.0,
            opts (str): different options like those you can use in root hist
                Scale() method
            multipstring (bool): set to true, makes the multiplier string for this pad (useful for panel plots).
            Returns:
                None***
        """
        scale = value
        if "padscale" not in self:
            self.padscale = 1.0
        if "undo" in opts:  # and self.padscale != 1.0:
            if self.padscale == 1.0:
                return
            self.hists_arescaled = False
            scale = 1.0 / self.padscale
            self.padscale = 1.0
            del self.multip_string
        if scale < 0.0:
            print("BAD SCALE")
            return

        if "width" in rootopts:
            if "widthnormed" in self:
                if self.widthnormed:
                    # You've already width norm'd this hist.
                    print(
                        "PlotHist.Scale: \tWARNING requested to width normalize a hist that's already width norm'd. I won't do that."
                    )
                    rootopts.replace("width", "")
                else:
                    self.widthnormed = True
            else:
                self.widthnormed = True

        members = inspect.getmembers(self)
        for name, val in members:
            if "ratio" in name:
                continue
            # member = getattr(self, name)
            if type(getattr(self, name)) == dict:
                for key in getattr(self, name):
                    if type(getattr(self, name)[key]) not in self.hist_testtypes:
                        break
                    getattr(self, name)[key].Scale(scale, rootopts)
                    # print("did scale")
                    # print(name)
                    # getattr(self, name)[key].Print()
                continue
            if type(getattr(self, name)) not in self.hist_testtypes:
                continue
            getattr(self, name).Scale(scale, rootopts)
            # print("did scale")
            # getattr(self, name).Print()
            # print(name)
        # sys.exit(1)
        # If you have stacks, you need to remake them
        self.SetStacks(self.stackopts)

        # This is what will be recorded
        self.padscale *= scale
        self.hists_arescaled = True
        # self.SetMaximum()
        if "multipstring" in opts[:]:  # and "undo" not in opts:
            # padscale = scale*self.padscale
            multip_string = "#times {:g}".format(float("{:.{p}g}".format(self.padscale, p=2)))
            self.multip_string = multip_string

    def GetScale(self):
        if "padscale" in self:
            return self.padscale
        return 1.0

    def ScaleOneMember(self, value, memberstoscale=[], opts=[], rootopts=""):
        scale = value
        if "memberscales" not in self:
            self.memberscales = {}

        members_list = memberstoscale
        if type(memberstoscale) == str:
            members_list = [memberstoscale]
        if "data" in tmp_memberscales:
            members_list.remove("data")
            members_list += ["data_mnv_dict", "data_syst_dict", "data_stat_dict"]
            if self.ref_histtype == "data":
                membertoscale += ["ref_hist"]
        if "mc" in tmp_memberscales:
            members_list.remove("mc")
            members_list += ["mc_mnv_dict", "mctot_mnv", "mctot_cv", "mctot_band"]
            if self.ref_histtype == "mc":
                membertoscale += ["ref_hist"]
        if "misc" in tmp_memberscales:
            members_list.remove("misc")
            members_list = ["misc_mnv_dict"]

        scales_list = [scale for i in range(len(members_list))]

        if "undo" in opts:
            do_undo = False
            for i in range(len(members_list)):
                name = members_list[i]
                if name in self.memberscales:
                    scales_list[i] = 1.0 / self.memberscales[name]
                    do_undo = True
                else:
                    scales_list[i] = 1.0
            if not do_undo:
                print(
                    "PlotHist.ScaleOneMember: \tWARNING asked to undo scales on some hists but none were scaled by me before. Doing nothing..."
                )
                return
        good_scales = False
        for i in range(len(scales_list)):
            tmp_scale = scales_list[i]
            if tmp_scale < 1.0:
                scales_list[i] = 1.0
            else:
                good_scales = True
        if not good_scales:
            print(
                "PlotHist.ScaleOneMember: \tWARNING tried to do negative scales. Returning nothing..."
            )
            print(scales_list)
            return

        if "width" in rootopts:
            if "widthnormed" in self:
                if self.widthnormed:
                    # You've already width norm'd this hist.
                    print(
                        "PlotHist.ScaleOneMember: \tWARNING requested to width normalize a hist that's already width norm'd. I won't do that."
                    )
                    rootopts.replace("width", "")

        tmp_memberscales = {}
        for i in range(len(members_list)):
            name = members_list[i]
            if type(getattr(self, name)) == dict:
                for key in getattr(self, name):
                    if type(getattr(self, name)[key]) in self.hist_testtypes:
                        getattr(self, name)[key].Scale(scales_list[i], rootopts)
                        tmp_memberscales[name] = scales_list[i]
            if type(getattr(self, name)) in self.hist_testtypes:
                getattr(self, name).Scale(scales_list[i], rootopts)
                tmp_memberscales[name] = scales_list[i]
        # Store the scales for later...
        for member in tmp_memberscales:
            if member not in self.memberscales:
                self.memberscales[member] = tmp_memberscales[member]
            else:
                self.memberscales[member] *= tmp_memberscales[member]
        # If you have stacks, you need to remake them probably
        self.SetStacks(self.stackopts)

    def DoDataAreaNorm(
        self, do_mc=True, do_datacomp=False, do_misc=False, inclflows=False, rootopts=""
    ):
        """
        Area normalize the other hists to the data

        Args:
            do_mc (bool): norm the mc
            do_datacomp (bool): normalize the other data hists
            do_misc (bool): norm the misc hists
            inclflows (bool): include the under and overflows. This requires some care bc the hists may be 1D or 2D and would then require different args in Integral()
        """
        if "is_normdtodata" in self:
            if self.is_normdtodata:
                print("PlotHist.DoDataAreaNorm: \tWARNING I already did the area norm")

        else:
            self.is_normdtodata = False

        if "data_mnv_dict" not in self:
            print("PlotHist.DoDataAreaNorm: \tWARNING I have no data hist to reference")
            return
        # if "base" in self.data_mnv_dict:
        #     dataref_key = "base"
        # elif "data" in self.data_mnv_dict:
        #     dataref_key = "data"
        # else:
        dataref_key = list(self.data_mnv_dict.keys())[0]
        tointegrate_dict = {"data": {}}
        for key in self.data_mnv_dict:
            tointegrate_dict["data"][key] = self.data_mnv_dict[key].Clone()
            if not do_datacomp:
                break
        if do_mc and "mctot_mnv" in self:
            tointegrate_dict["mc"] = {"mctot": self.mctot_mnv.Clone()}
        if do_misc and "misc_minv_dict" not in self:
            tointegrate_dict["misc"] = {}
            for key in self.misc_minv_dict:
                tointegrate_dict["misc"][key] = self.misc_minv_dict[key].Clone()
        dataref_hist = tointegrate_dict["data"][dataref_key]
        is2d = False
        if type(dataref_hist) in [type(MnvH2D()), type(TH1D())]:
            is2d = True
        dataref_area = 1.0
        if not inclflows:
            dataref_area = dataref_hist.Integral(rootopts)
        else:
            if is2d:
                dataref_area = dataref_hist.Integral(
                    0, self.n_xbins + 1, 0, self.n_ybins + 1, rootopts
                )
            else:
                dataref_area = dataref_hist.Integral(0, self.n_xbins + 1, rootopts)
        if dataref_area <= 0.0:
            print(
                "PlotHist.DoDataAreaNorm: \tWARNING bad value for data area %.02f. Returning..."
                % dataref_area
            )
            return

        mc_areascale = -1.0
        datacomp_areascales = {}
        misc_areascales = {}
        scale_dict = {}
        for histtype in tointegrate_dict:
            scale_dict[histtype] = {}
            for key in tointegrate_dict[histtype]:
                if histtype == "data" and key == dataref_key:
                    scale_dict[histtype][key] = 1.0
                tmp_hist = tointegrate_dict[histtype][key]
                tmp_area = 1.0
                if not inclflows:
                    tmp_area = tmp_hist.Integral(rootopts)
                else:
                    if is2d:
                        tmp_area = tmp_hist.Integral(
                            0, self.n_xbins + 1, 0, self.n_ybins + 1, rootopts
                        )
                    else:
                        tmp_area = tmp_hist.Integral(0, self.n_xbins + 1, rootopts)
                scale = tmp_area / dataref_area
                if tmp_area <= 0.0:
                    scale = 1.0
                scale_dict[histtype][key] = scale
                if histtype == "data":
                    datacomp_areascales[key] = scale
                if histtype == "mc":
                    mc_areascale = scale
                if histtype == "misc":
                    misc_areascales[key] = scale
        del tointegrate_dict
        for key in datacomp_areascales:
            self.data_mnv_dict[key].Scale(datacomp_areascales[key], rootopts)
            if "data_syst_dict" in self:
                self.data_syst_dict[key].Scale(datacomp_areascales[key], rootopts)
            if "data_stat_dict" in self:
                self.data_stat_dict[key].Scale(datacomp_areascales[key], rootopts)
        for key in misc_areascales:
            self.misc_mnv_dict[key].Scale(misc_areascales[key], rootopts)
        if mc_areascale != -1.0:
            self.mctot_mnv.Scale(mc_areascale, rootopts)
            if "mctot_cv" in self:
                self.mctot_cv.Scale(mc_areascale, rootopts)
                self.mctot_band.Scale(mc_areascale, rootopts)
            for key in self.mc_mnv_dict:
                self.mc_mnv_dict[key].Scale(mc_areascale, rootopts)

        if "stacks_set" in self:
            if self.stacks_set:
                self.SetStacks()

    def SetPlotInfo(self, i_plotinfo_dict):

        self.sample = (i_plotinfo_dict["sample"],)
        self.datatuned = (i_plotinfo_dict["datatuned"],)
        self.mctuned = (i_plotinfo_dict["mctuned"],)
        self.outdir = i_plotinfo_dict["outdir"]

        if "dummycanvasname" in i_plotinfo_dict:
            self.dummy_canvas_name = i_plotinfo_dict["dummycanvasname"]

    def GetLegend(self, x1=-1.0, y1=-1.0, x2=-1.0, y2=-1.0, opts=[], i_do_ratio=False):
        """
        Opts here should be the same as those that are used in DrawHistsOnPad
        """
        dodata = False
        docompdata = False
        domc = False
        domctot = False
        dobreakdown = False
        domisc = False
        do_ratio = False
        no_bkg = False
        if "nodata" not in opts and "data_mnv_dict" in self:
            dodata = True
            if "docompdata" in opts:
                docompdata = True
        if "nomc" not in opts and "mc_mnv_dict" in self:
            domc = True
            if "nobreakdown" not in opts:
                dobreakdown = True
            elif "mctot_mnv" in self:
                domctot = True
            if "domctot" in opts and "mctot_mnv" in self:
                domctot = True
        if "domisc" in opts and "misc_mnv_dict" in self:
            domisc = True
        if ("doratio" in opts or i_do_ratio) and self.ratios_set:
            do_ratio = True
        elif not self.ratios_set:
            do_ratio = False

        if do_ratio:
            no_bkg = True

        data_style = "pe"
        mc_style = "fl"
        if do_ratio:
            mc_style = "l"

        data_legdict_list = []
        mctot_legdict_list = []
        mc_legdict_list = []
        misc_legdict_list = []
        if dodata:
            # print(">>>>>>>>> adding data to legend")
            for key in self.data_mnv_dict:
                if do_ratio and "data_mnv_ratio_dict" in self:
                    tmp_hist = self.data_mnv_ratio_dict[key]
                else:
                    tmp_hist = self.data_mnv_dict[key]
                # tmp_title = "Data"
                tmp_title = tmp_hist.GetTitle()
                if type(tmp_hist) in [type(MnvH1D()), type(MnvH2D())]:
                    if len(tmp_hist.GetVertErrorBandNames()) != 0:
                        tmp_title += "(stat. + syst.)"
                tmp_legdict = {
                    "hist": tmp_hist,
                    "title": tmp_title,
                    "style": data_style,
                }
                data_legdict_list.append(tmp_legdict)
        if domctot or do_ratio:
            if do_ratio and "mctot_mnv_ratio" in self:
                tmp_hist = self.mctot_mnv_ratio
            else:
                tmp_hist = self.mctot_mnv
            tmp_legdict = {
                "hist": tmp_hist,
                "title": tmp_hist.GetTitle(),
                "style": mc_style,
            }
            mctot_legdict_list.append(tmp_legdict)
        if dobreakdown:
            tmp_keys = list(self.mc_mnv_dict.keys())
            mc_keys = tmp_keys
            # need to order the keys if they're inttypes
            if type(tmp_keys[0]) == int:
                mc_keys = []
                # These are the signal types
                base_keys = [key for key in tmp_keys if key < 10 and key != 0]
                # this gets the background types next to the signal types
                for base_key in base_keys:
                    mc_keys += [key for key in tmp_keys if key % 10 == base_key]
                if no_bkg:
                    mc_keys = base_keys
            # TODO making the legend for the particle hists, this is kinda hard coded
            elif "proton_qelike" in tmp_keys:
                tmp_outlist = []
                found_parts = []
                for key in tmp_keys:
                    part = key.split("_")[0]
                    if part in found_parts:
                        continue
                    found_parts.append(part)
                    tmp_outlist += [partcat for partcat in tmp_keys if part in partcat]
                mc_keys = tmp_outlist
            for key in mc_keys:
                if do_ratio and "mc_mnv_ratio_dict" in self:
                    tmp_hist = self.mc_mnv_ratio_dict[key]
                else:
                    tmp_hist = self.mc_mnv_dict[key]
                tmp_legdict = {
                    "hist": tmp_hist,
                    "title": tmp_hist.GetTitle(),
                    "style": mc_style,
                }
                mc_legdict_list.append(tmp_legdict)
        if domisc:
            for key in self.misc_mnv_dict:
                if do_ratio and "misc_mnv_ratio_dict" in self:
                    tmp_hist = self.misc_mnv_ratio_dict[key]
                else:
                    tmp_hist = self.misc_mnv_dict[key]
                tmp_legdict = {
                    "hist": tmp_hist,
                    "title": tmp_hist.GetTitle(),
                    "style": mc_style,
                }
                misc_legdict_list.append(tmp_legdict)

        legend = self.MakeLegend(
            x1=x1,
            y1=y1,
            x2=x2,
            y2=y2,
            data_legdict_list=data_legdict_list,
            mctot_legdict_list=mctot_legdict_list,
            mc_legdict_list=mc_legdict_list,
            misc_legdict_list=misc_legdict_list,
        )

        return legend

    def MakeLegend(
        self,
        x1=-1.0,
        y1=-1.0,
        x2=-1.0,
        y2=-1.0,
        i_legdict_list=[],
        data_legdict_list=[],
        mctot_legdict_list=[],
        mc_legdict_list=[],
        misc_legdict_list=[],
    ):
        """
        Make a legend from a set of hists. The input lists should have entries of dicts with the hist, the title, and the style
        Args:
            i_legdict_list (list of dicts): this is for a big raw list, it doesn't do anything with it except to make it 2 columns if needed. Other lists will be skipped
            data_legdict_list (list of dicts): data hists, will do these first, and add a dummy space if needed
            mctot_legdict_list (list of dicts): mctot hist, will do this next and add a dummy space if needed
            mc_legdict_list (list of dicts): all the mc hists
            misc_legdict_list (list of dicts): all the misc hists
        """
        if x1 == -1.0 or y1 == -1.0 or x1 == -1.0 or y2 == -1.0:
            out_leg = TLegend()
        else:
            out_leg = TLegend(x1, y1, x2, y2)
        # TODO make these config'able
        # out_leg.SetTextSize(0.04) #TODO maybe make this algorithmic based on size of pad and distances to primitives
        out_leg.SetBorderSize(0)
        out_leg.SetFillColor(-1)
        out_leg.SetTextFont(42)
        # This takes a raw list of all the hists you want. It only makes it 2 columns if there's a ton of entries
        if len(i_legdict_list) != 0:
            print("PlotHist.MakeLegend:\tMaking a legend from a big dict list")
            if len(i_legdict_list) > 6:
                out_leg.SetNColumns(2)
            for legdict in i_legdict_list:
                out_leg.AddEntry(legdict["hist"], legdict["title"], legdict["style"])
            return out_leg

        # If no big list, check the smaller dicts
        n_entries = (
            len(data_legdict_list)
            + len(mctot_legdict_list)
            + len(mc_legdict_list)
            + len(misc_legdict_list)
        )
        if n_entries > 6:
            out_leg.SetNColumns(2)
            # Figure out if you need a dummy now
            if (len(data_legdict_list) + len(mctot_legdict_list)) % 2 != 0:
                # If a dummy is there and they're odd, remove the dummy
                dummy_entry_dict = {
                    "hist": 0,
                    "title": "",
                    "style": "",
                }
                if len(mctot_legdict_list) == 0:
                    # Add a dummy otherwise
                    mctot_legdict_list.append(dummy_entry_dict)
                elif mctot_legdict_list[-1]["hist"] == 0:
                    bad_dict = mctot_legdict_list.pop(-1)
                else:
                    # Add a dummy otherwise
                    mctot_legdict_list.append(dummy_entry_dict)

        for legdict in data_legdict_list:
            out_leg.AddEntry(legdict["hist"], legdict["title"], legdict["style"])
        for legdict in mctot_legdict_list:
            out_leg.AddEntry(legdict["hist"], legdict["title"], legdict["style"])
        for legdict in mc_legdict_list:
            out_leg.AddEntry(legdict["hist"], legdict["title"], legdict["style"])
        for legdict in misc_legdict_list:
            out_leg.AddEntry(legdict["hist"], legdict["title"], legdict["style"])

        return out_leg

    def DrawTextsOnCanvas(self, is_panel=True, proj="x", opts=[]):
        textsize = 0.05
        self.prelim_string = "MINER#it{^{}#nu}A Work In Progress"
        self.chi2_string = "#it{#chi^{2}} = "

        if "prelim" in opts:
            prelim_font = 112
            prelim_color = ROOT.kRed + 1
            prelim_textsize = textsize * 0.57
            prelim_latex = ROOT.TLatex()
            prelim_latex.SetNDC()
            prelim_latex.SetTextColor(prelim_color)
            prelim_latex.SetTextFont(prelim_font)
            prelim_latex.SetTextSize(prelim_textsize)
        if "chi2" in opts and "chi2_dict" in self:
            tmp_chi2 = self.chi2_dict["base"]
            self.chi2_string = "#it{#chi^{2}} = %.02f" % (tmp_chi2)
            chi2_font = 42
            chi2_textsize = textsize * 0.7
            chi2_latex = ROOT.TLatex()
            chi2_latex.SetNDC()
            chi2_latex.SetTextFont(chi2_font)
            chi2_latex.SetTextSize(chi2_textsize)
        if "datapot" in opts:
            self.datapot_string1 = "#it{POT Normalized}"
            self.datapot_string2 = "#it{Data POT}: 1.12 #times 10^{21}"
            pot_font = 42
            pot_textsize = textsize * 0.6
            latex = ROOT.TLatex()
            latex.SetNDC()
            latex.SetTextFont(pot_font)
            latex.SetTextSize(pot_textsize)
        if "dobinrange" in opts:
            if "binrange_is_drawn" not in self:
                self.binrange_is_drawn = False
            if not self.binrange_is_drawn:
                # if 'binrange_latex' not in self and 'range_string' in self:
                #     self.SetStringsOnPad()
                binrange_xpos = 1.0 - (i_pad.GetRightMargin()) - 0.01
                binrange_ypos = 1.0 - (i_pad.GetTopMargin()) - 0.01
                if "binrange_latex" in self:
                    self.binrange_is_drawn = True
                    self.binrange_latex.DrawLatex(
                        binrange_xpos,
                        binrange_ypos,
                        self.binrange_latex.GetTitle(),
                    )
        # self.scale_is_drawn = False
        if "doscale" in opts:
            if "scale_is_drawn" not in self:
                self.scale_is_drawn = False
            if not self.scale_is_drawn:
                scale_xpos = 1.0 - (i_pad.GetRightMargin()) - 0.01
                scale_ypos = 1.0 - (i_pad.GetTopMargin()) - 0.052
                if self.binrange_is_drawn:
                    # scale_ypos = binrange_ypos - 0.5* self.multip_latex.GetTextSize() - 0.5 * self.binrange_latex.GetTextSize() - 0.01
                    scale_ypos = binrange_ypos - 1.0 * self.binrange_latex.GetTextSize() - 0.01
                if "multip_latex" in self:
                    self.multip_latex.DrawLatex(
                        scale_xpos, scale_ypos, self.multip_latex.GetTitle()
                    )
                    self.scale_is_drawn = True

        return

    def SetTextDimensions(self, i_pad, opts=[]):
        """
        Checks the texts that are members, finds their right size and sets their location

        Args:
            i_pad (TPad or TCanvas): the pad you're working on.
        """
        if "texts_to_draw_dict" not in self:
            return

        latex_dict = {}
        if self.draw_chi2:
            if "datamc_chi2_dict" not in self:
                self.SetChi2Dicts()
            chi2 = self.datamc_chi2_dict[self.chi2_texttodo]["chi2"]
            ndf = self.datamc_chi2_dict[self.chi2_texttodo]["ndf"]
            chi2_latex, ndf_latex, chi2perndf_latex

    def SetCanvasBaseName(self, basename):
        """
        Set a basename for canvases. It's good practice to have unique names for each canvas globally, so you will need to add a tag to these.
        """
        if "canvas_basename" in self:
            print(
                "PlotHist.SetCanvasBaseName(): \tWARNING canvas_basename already set. Changing from %s to %s"
                % (self.canvas_basename, basename)
            )
        self.canvas_basename = basename

    def MakeUniqueCanvasName(self, i_basename=""):
        """
        Makes a unique canvas basename so you can avoid pyroots issues with multiple canvases with the same name
        """
        basename = i_basename
        if i_basename == "":
            if "canvas_basename" not in self:
                basename = "canvas"
            else:
                basename = self.canvas_basename
        uniq_name = "%s_canvas%03d" % (basename, self.canvas_counter)
        self.increment_canvas()
        return uniq_name

    def SetStacks(self, opts=[]):
        if "stacks_set" not in self:
            self.stacks_set = False
        if "mc_mnv_dict" in self:
            self.mc_stack = self.MakeStack(i_hist_dict=self.mc_mnv_dict)
            self.mc_stack_nofill = self.MakeStack(i_hist_dict=self.mc_mnv_dict, opts=["nofill"])
            self.stacks_set = True

    def MakeStack(self, i_hist_dict, i_stack=0, i_order=[], opts=[]):
        """
        Make a stack of input histograms in reverse order of the input dict?

        Args:
            i_hist_dict (dict of hists): dicitonary of histograms. Order matters here.
            i_order (list of str): list of the keys in the dict in the order you want to put them in. Allows for subset of keys in the dict to be used.
            opts (list of str): options:
                "nofill": remove any fill in the hists, so they are just lines
                "noreverse": do not reverse the input hists
                "multilinestyle": useful for ratios with sig and bkg, only works if you have two hists or i_order is two
                "isbackground": if it's a background, make the fill style hashed
                "issignal": if it's signal, make the fill style solid
        Returns:
            A THStack

        """
        order = []
        if len(i_order) != 0:
            order = i_order
        elif "noreverse" in opts:
            order = list(i_hist_dict.keys())
        else:
            order = reversed(list(i_hist_dict.keys()))

        if "doublestack" in opts and len(order) != 2:
            print(
                "PlotHist1D.MakeStack \tWARNING: double stack requested, but more than two hists. Defaulting to all hists in dict."
            )

        stackname = "stack_%s_%03d" % ("_".join(opts), self.stack_counter)
        self.increment_stack()
        stack = THStack(stackname, stackname)
        if i_stack != 0:
            stack = i_stack.Clone()
        first = True

        # First get hists looking right
        new_hist_dict = {}
        # various line styles, they only go up to 10 though, so be careful
        linestyle_list = [i + 1 for i in range(len(i_hist_dict)) if i < 9]
        if "noreverse" not in opts:
            linestyle_list = reversed(linestyle_list)
        # This is used to index through the line styles
        linestyle_index = 0
        for key in order:
            tmp_hist = i_hist_dict[key].Clone()
            if "nofill" in opts:
                tmp_hist.SetLineColor(tmp_hist.GetFillColor())
                tmp_hist.SetFillStyle(0)
            elif "issignal" in opts:
                tmp_hist.SetFillStyle(1001)
            elif "isbackground" in opts:
                tmp_hist.SetFillStyle(self.bkgfillstyle)
            if "multilinestyle" in opts:
                # Cycle back through the line styles if you've used them all
                if linestyle_index == len(linestyle_list):
                    linestyle_index == 0
                # If the hist has no entries, set it to the linestyle of the hist that will go below it
                if tmp_hist.GetEntries() == 0 and linestyle_index != 0:
                    linestyle_index -= 1
                tmp_hist.SetLineStyle(linestyle_list[linestyle_index + 1])
                linestyle_index += 1
            stack.Add(tmp_hist)
            first = False
        return stack

    # TODO General plotter (to both do 1D or 2d heatmap style)
    def DrawHistsOnCanvas(self):
        """
        Generic method for plotting things
        """
        # Actually not sure if this makes sense to have...
        return

    def SetHistTexts(self, i_axislabel_size=-1.0, i_axistitle_size=-1.0, x_ndivs=504, y_ndivs=504):
        """
        Set the hist texts on the dummy hist, mostly for the axes
        """
        axislabel_size = i_axislabel_size
        if i_axislabel_size < 0 and "axistitle_size" in self:
            axislabel_size = self.axislabel_size
        if i_axislabel_size < 0:
            axislabel_size = self.axislabel_size

        axistitle_size = i_axistitle_size
        if i_axistitle_size < 0 and "axistitle_size" in self:
            axistitle_size = self.axistitle_size
        elif i_axistitle_size < 0:
            axistitle_size = 0.07

        if "dummy_hist" in self:
            self.dummy_hist.GetXaxis().SetNdivisions(x_ndivs)
            self.dummy_hist.GetXaxis().SetLabelSize(axislabel_size)
            if self.x_logx:
                self.dummy_hist.GetXaxis().SetLabelSize(axislabel_size * 0.7)
            self.dummy_hist.GetXaxis().SetTitle(self.x_title)
            self.dummy_hist.GetXaxis().CenterTitle()
            self.dummy_hist.GetXaxis().SetTitleSize(axistitle_size)

            self.dummy_hist.GetYaxis().SetNdivisions(y_ndivs)
            self.dummy_hist.GetYaxis().SetLabelSize(axislabel_size)
            if self.x_logy:
                self.dummy_hist.GetYaxis().SetLabelSize(axislabel_size * 0.7)
            self.dummy_hist.GetYaxis().SetTitle(self.x_vert_title)
            self.dummy_hist.GetYaxis().CenterTitle()
            self.dummy_hist.GetYaxis().SetTitleSize(axistitle_size)

            if "title" in self:
                self.dummy_hist.SetTitle(self.title)

        return

    def SetRatioTexts(
        self, i_axislabel_size=-1.0, i_axistitle_size=-1.0, x_ndivs=504, y_ndivs=504
    ):
        """
        Set the hist texts on the dummy hist, mostly for the axes
        """
        if not self.ratios_set:
            print(
                "PlotHist1D.DrawDummyRatioOnPad: \tWARNING: ratios not set will try building them now"
            )
            self.SetRatioHists()

        axislabel_size = i_axislabel_size
        if i_axislabel_size < 0 and "axislabel_size" in self:
            axislabel_size = self.axislabel_size
        elif i_axislabel_size < 0:
            axislabel_size = 0.05

        axistitle_size = i_axistitle_size
        if i_axistitle_size < 0 and "axistitle_size" in self:
            axistitle_size = self.axistitle_size
        elif i_axislabel_size < 0:
            axistitle_size = 0.07

        if "dummy_ratio_hist" in self:
            self.dummy_ratio_hist.GetXaxis().SetNdivisions(x_ndivs)
            self.dummy_ratio_hist.GetXaxis().SetLabelSize(axislabel_size)
            self.dummy_ratio_hist.GetXaxis().SetTitle(self.x_title)
            self.dummy_ratio_hist.GetXaxis().CenterTitle()
            self.dummy_ratio_hist.GetXaxis().SetTitleSize(axistitle_size)

            self.dummy_ratio_hist.GetYaxis().SetNdivisions(y_ndivs)
            self.dummy_ratio_hist.GetYaxis().SetLabelSize(axislabel_size)
            self.dummy_ratio_hist.GetYaxis().SetTitle("Ratio to %s" % (self.ref_hist.GetTitle()))
            # self.dummy_ratio_hist.GetYaxis().SetTitle("Data/MC")
            self.dummy_ratio_hist.GetYaxis().CenterTitle()
            self.dummy_ratio_hist.GetYaxis().SetTitleSize(axistitle_size)
            self.dummy_ratio_hist.GetYaxis().SetTitleFont(
                self.dummy_hist.GetYaxis().GetTitleFont()
            )

            if "title" in self:
                self.dummy_ratio_hist.SetTitle(self.title)

        return

    # TODO other generic methods?


class PlotHist1D(PlotHist):
    # Count the number of stacks, used for naming, which might keep things from going haywire?
    def __init__(self, i_hist_dict, title="", i_varinfo_dict={}, opts=[]):
        super().__init__(
            i_hist_dict=i_hist_dict,
            title=title,
            i_varinfo_dict=i_varinfo_dict,
            opts=opts,
        )
        # This gets used later
        self.padscale = 1.0
        if self.x_info_set:
            self.varinfo_set = True
        self.stacks_set = False
        self.stackopts = []
        self.SetStacks(opts=self.stackopts)
        # if "mc_mnv_dict" in self:
        #     self.mc_stack = self.MakeStack(
        #         i_hist_dict=self.mc_mnv_dict,
        #     )
        #     self.mc_stack_nofill = self.MakeStack(i_hist_dict=self.mc_mnv_dict, opts=["nofill"])
        self.ratios_set = False

    # @classmethod
    def SetStacks(self, opts=[]):
        """
        Extension to build double stack ratio hists
        """
        super().SetStacks(opts=opts)
        if "mc_mnv_ratio_dict" in self:
            # Check if the type bkgs are there
            if 11 in self.mc_mnv_ratio_dict:
                # build the dicts
                mc_ratio_doublestack_dict = {}
                for sigkey in self.mc_mnv_ratio_dict:
                    if sigkey > 10:
                        continue
                    tmp_dict = {sigkey: self.mc_mnv_ratio_dict[sigkey].Clone()}
                    for bkgkey in self.mc_mnv_ratio_dict:
                        if bkgkey <= 10 or bkgkey % 10 != sigkey:
                            continue
                        tmp_dict[bkgkey] = self.mc_mnv_ratio_dict[bkgkey].Clone()
                    mc_ratio_doublestack_dict[sigkey] = self.MakeStack(
                        i_hist_dict=tmp_dict, opts=["nofill", "multilinestyle"]
                    )
                self.mc_ratio_doublestack_dict = mc_ratio_doublestack_dict
                self.stacks_set = True

    def Scale(self, value=-1.0, opts=[], rootopts=""):
        super().Scale(value=value, opts=opts[:], rootopts=rootopts)
        if "ratios_set" in self:
            if self.ratios_set:
                self.SetRatioHists()

    # @classmethod
    def ScaleOneMember(self, value, memberstoscale=[], opts=[], rootopts=""):
        super().ScaleOneMember(value, memberstoscale=memberstoscale, opts=opts, rootopts=rootopts)
        if "ratios_set" in self:
            if self.ratios_set:
                self.SetRatioHists()

    # @classmethod
    def DoDataAreaNorm(
        self, do_mc=True, do_datacomp=False, do_misc=False, inclflows=False, rootopts=""
    ):
        super().DoDataAreaNorm(
            do_mc=do_mc,
            do_datacomp=do_datacomp,
            do_misc=do_misc,
            inclflows=inclflows,
            rootopts=rootopts,
        )
        if "ratios_set" in self:
            if self.ratios_set:
                self.SetRatioHists()

    def GetPadMax(self, isratio=False):
        """
        Get the maximum of all the hists in the pad

        Args:
            isratio (bool): TODO
        Returns:
            padmax (float): if nothing is bigger than 0.0, it will return 1.0
        """

        pad_max = 0.0
        if "data_mnv_dict" in self and "data_syst_dict" not in self:
            data_syst_dict = {}
            data_stat_dict = {}
            for key in self.data_mnv_dict:
                tmp_hist = self.data_mnv_dict[key].Clone()
                data_syst_dict[key], data_stat_dict[key] = self.GetDataSystAndStat(
                    i_data_hist=tmp_hist
                )
            self.data_syst_dict = data_syst_dict
            self.data_stat_dict = data_stat_dict
        if "data_syst_dict" in self:
            data_max = max(
                [
                    self.GetHistWithErrorMax(self.data_syst_dict[key])
                    for key in list(self.data_syst_dict.keys())
                ]
            )
            # if data_max > pad_max: pad_max = data_max
            pad_max = max(pad_max, data_max)
        elif "data_stat_dict" in self:
            data_max = max(
                [
                    self.GetHistWithErrorMax(self.data_stat_dict[key])
                    for key in list(self.data_stat_dict.keys())
                ]
            )
            # if data_max > pad_max: pad_max = data_max
            pad_max = max(pad_max, data_max)
        if "mctot_mnv" in self:
            # if 'mctot_cv' not in self:
            #     self.mctot_cv, self.mctot_band = self.GetMCCVAndBand(self.mctot_mnv)
            mc_max = self.GetHistWithErrorMax(self.mctot_mnv)
            # if mc_max > pad_max: pad_max = mc_max
            pad_max = max(pad_max, mc_max)
        elif "misc_mnv_dict" in self:
            misc_max = -1.0
            for key in self.misc_mnv_dict:
                tmp_hist = self.misc_mnv_dict[key].Clone()
                # if type(tmp_hist) == type(MnvH1D()):
                #     tmp_hist = self.misc_mnv_dict[key].GetCVHistoWithError()
                tmp_misc_max = self.GetHistWithErrorMax(tmp_hist)
                misc_max = max(misc_max, tmp_misc_max)
            # if misc_max > pad_max: pad_max = misc_max
            pad_max = max(pad_max, mc_max)
        # if there's nothing in the pad, set it to 1 so things don't freak out
        if pad_max == 0.0:
            print(
                "PlotHist1D.GetPadMax \t WARNING: hists in pad have a max of 0, returning 1.0 so math will work"
            )
            pad_max = 1.0
        return pad_max

    def GetRatioMax(self):
        """
        Get the maximum of the ratio hists only
        """
        ratio_max = 2.0
        members = inspect.getmembers(self)
        for name, val in members:
            if "ratio" not in name:
                continue
            if type(getattr(self, name)) in self.allhist_testtypes:
                tmp_max = self.GetHistWithErrorMax(getattr(self, name))
                ratio_max = max(tmp_max, ratio_max)
            if type(getattr(self, name)) == dict:
                for key in getattr(self, name):
                    if type(getattr(self, name)[key]) not in self.allhist_testtypes:
                        continue
                    tmp_max = self.GetHistWithErrorMax(getattr(self, name)[key])
                    ratio_max = max(tmp_max, ratio_max)
        return ratio_max

    # def Scale_old(self, value=-1.0, opts="", multipstring=False, onemember=""):
    #     """
    #     Scale all the hists in here by some value.

    #     Args:
    #         value (float): by a user set value, defaults to -1.0,
    #         opts (str): different options like those you can use in root hist
    #             Scale() method
    #         multipstring (bool): set to true, makes the multiplier string for this pad (useful for panel plots).
    #         onemember (str): name of attr in object if you want to only scale a
    #             single hist in here
    #         Returns:
    #             None***
    #     """
    #     if value < 0:
    #         return
    #     pad_scale = value
    #     if multipstring and onemember == "":
    #         # This shortens it to 2 sig figs
    #         multip_string = "#times {:g}".format(float("{:.{p}g}".format(pad_scale, p=2)))
    #         self.multip_string = multip_string
    #     if value == 1.0:
    #         return
    #     members = inspect.getmembers(self)
    #     foundonemember = False
    #     for name, val in members:
    #         if "ratio" in name:
    #             continue
    #         if onemember != "":
    #             if name != onemember:
    #                 continue
    #             else:
    #                 foundonemember = True
    #         if type(getattr(self, name)) == dict:
    #             # tmp_baddict = False
    #             for key in getattr(self, name):
    #                 if type(getattr(self, name)[key]) not in self.hist_testtypes:
    #                     break
    #                 getattr(self, name)[key].Scale(pad_scale, opts)
    #             if foundonemember:
    #                 break
    #             continue
    #         if type(getattr(self, name)) not in self.hist_testtypes:
    #             if foundonemember:
    #                 break
    #             continue
    #         getattr(self, name).Scale(pad_scale, opts)
    #         if foundonemember:
    #             break
    #     # If you have stacks, you need to remake them
    #     if "mc_stack" in self:
    #         self.mc_stack = self.MakeStack(
    #             i_hist_dict=self.mc_mnv_dict,
    #         )
    #     if "mc_stack_nofill" in self:
    #         self.mc_stack_nofill = self.MakeStack(i_hist_dict=self.mc_mnv_dict, opts=["nofill"])
    #     if not foundonemember and onemember != "":
    #         print("PlotHist1D.Scale \tWARNING: could not find single member %s" % onemember)
    #         return
    #     self.SetMaximum()

    def SetMaximum(self, value=-1.0, headroom_scale=-1.0, isratio=False):
        """
        Set the maximum for everything in the pad including headroom

        Args:
            value (float): default -1.0, if not default, will use this as user
                specified max. If default, will find the padmax and use that
                instead.
            headroom_scale (float): factor applied to give headroom to things
                in the pad. If default, will apply 1.2 as headroom, 2.0 if logy set
            isratio (bool): set if you want to do the ratio ones only

        """
        if headroom_scale < 0.0:
            if self.x_logy:
                headroom_scale = 2.0
            else:
                headroom_scale = 1.2
        # If there's a log axis, give yourself a little more headroom
        # elif self.logy:
        #     headroom_scale = 2.0
        # if it's set by the user, set that one so it sticks for any other changes made
        # else:
        #     self.headroom_scale = headroom_scale
        # Get the max for the pad from the user set, if not use the calculated one
        padmax = value
        if value < 0.0:
            padmax = self.GetPadMax()
        self.padmax = padmax

        # Set the maxes of all the hists
        members = inspect.getmembers(self)
        for name, val in members:
            if "ratio" in name:
                continue
            if type(getattr(self, name)) in self.allhist_testtypes:
                getattr(self, name).SetMaximum(headroom_scale * padmax)
            if type(getattr(self, name)) == dict:
                for key in getattr(self, name):
                    if type(getattr(self, name)[key]) not in self.allhist_testtypes:
                        continue
                    getattr(self, name)[key].SetMaximum(headroom_scale * padmax)
        if "dummy_hist" in self:
            self.dummy_hist.SetMaximum(headroom_scale * padmax)
        # If you're doing ratio hists, figure that out here too (useful for )

    def SetMinimum(self, value=-1.0):
        if value < 0.0:
            return
        members = inspect.getmembers(self)
        for name, val in members:
            if "ratio" in name:
                continue
            if type(getattr(self, name)) in self.allhist_testtypes:
                getattr(self, name).SetMinimum(value)
            if type(getattr(self, name)) == dict:
                for key in getattr(self, name):
                    if type(getattr(self, name)[key]) not in self.allhist_testtypes:
                        continue
                    getattr(self, name)[key].SetMinimum(value)
        if "dummy_hist" in self:
            self.dummy_hist.SetMinimum(value)

    def SetRatioHists(self):
        """
        Make all the ratio histograms based on the reference hist
        """
        if "ref_hist" not in self:
            return
        ref_hist = self.ref_hist.Clone()
        ref_mnv_ratio = ref_hist.Clone("ratio_line")
        ref_mnv_ratio.ClearAllErrorBands()
        ref_mnv_ratio.AddMissingErrorBandsAndFillWithCV(ref_hist)
        ref_mnv_ratio.Divide(ref_mnv_ratio, self.ref_hist, 1.0, 1.0)
        self.ref_mnv_ratio = ref_mnv_ratio.Clone()
        # if self.ref_histtype == "mc":
        self.ref_ratio_line, self.ref_ratio_band = self.GetMCCVAndBand(self.ref_mnv_ratio.Clone())
        self.ref_ratio_line.GetYaxis().SetTitle("Ratio to %s" % (ref_hist.GetTitle()))
        self.ref_ratio_band.GetYaxis().SetTitle("Ratio to %s" % (ref_hist.GetTitle()))
        # self.ref_ratio_line.GetYaxis().SetTitle("Ratio to MC")
        # self.ref_ratio_band.GetYaxis().SetTitle("Ratio to MC")
        self.ref_ratio_line.SetLineWidth(2 * self.ref_ratio_line.GetLineWidth())
        self.ref_ratio_band_drawopts = "9 E2 ]["
        self.ref_ratio_line_drawopts = "9 hist ]["
        # else:
        if self.ref_histtype == "data":
            self.ref_ratio_line, self.ref_ratio_band = self.GetDataSystAndStat(self.ref_mnv_ratio)
            self.ref_ratio_line.GetYaxis().SetTitle("Ratio to data")
            self.ref_ratio_band.GetYaxis().SetTitle("Ratio to data")
            self.ref_ratio_line_drawopts = "9 E1 X0"
            self.ref_ratio_band_drawopts = "9 E1 X0"
        self.ref_ratio_line.GetXaxis().SetTitle(self.x_title)
        self.ref_ratio_band.GetXaxis().SetTitle(self.x_title)
        self.ref_mnv_ratio = ref_mnv_ratio
        ratio_max = 2.0
        ratio_min = 0.0
        if "dummy_ratio_hist" not in self:
            self.SetDummyRatioHist(self.ref_mnv_ratio.Clone("dummy_ratio_hist"))
        # First make the ratio "line"
        if "data_mnv_dict" in self:
            data_mnv_ratio_dict = {}
            data_syst_ratio_dict = {}
            data_stat_ratio_dict = {}

            for key in self.data_mnv_dict:
                tmp_ratio_hist = self.GetRatioHist(
                    i_hist=self.data_mnv_dict[key],
                    i_ref_hist=ref_hist,
                )
                tmp_ratio_hist.SetLineWidth(self.data_mnv_dict[key].GetLineWidth())
                data_syst_ratio_dict[key], data_stat_ratio_dict[key] = self.GetDataSystAndStat(
                    i_data_hist=tmp_ratio_hist
                )
                data_mnv_ratio_dict[key] = tmp_ratio_hist
                tmp_max = self.GetHistWithErrorMax(tmp_ratio_hist)
                ratio_max = max(tmp_max, ratio_max)
                tmp_min = self.GetHistWithErrorMin(tmp_ratio_hist)
                ratio_min = min(tmp_min, ratio_min)
            self.data_mnv_ratio_dict = data_mnv_ratio_dict
            self.data_syst_ratio_dict = data_syst_ratio_dict
            self.data_stat_ratio_dict = data_stat_ratio_dict
            if "dummy_ratio_hist" not in self:
                for key in self.data_mnv_ratio_dict:
                    self.SetDummyRatioHist(self.data_mnv_ratio_dict[key].Clone("dummy_ratio_hist"))
                    break
        if "mc_mnv_dict" in self:
            mc_mnv_ratio_dict = {}
            for key in self.mc_mnv_dict:
                tmp_ratio_hist = self.GetRatioHist(
                    i_hist=self.mc_mnv_dict[key],
                    i_ref_hist=ref_hist,
                )
                color = self.mc_mnv_dict[key].GetFillColor()
                tmp_ratio_hist.SetLineColor(color)
                tmp_ratio_hist.SetFillStyle(0)
                mc_mnv_ratio_dict[key] = tmp_ratio_hist
            self.mc_mnv_ratio_dict = mc_mnv_ratio_dict
            self.mctot_mnv_ratio = self.GetRatioHist(
                i_hist=self.mctot_mnv,
                i_ref_hist=ref_hist,
            )
            self.mctot_cv_ratio, self.mctot_band_ratio = self.GetMCCVAndBand(
                i_mc_hist=self.mctot_mnv_ratio
            )
            tmp_max = self.GetHistWithErrorMax(self.mctot_mnv_ratio)
            ratio_max = max(tmp_max, ratio_max)
            tmp_min = self.GetHistWithErrorMin(self.mctot_mnv_ratio)
            ratio_min = min(tmp_min, ratio_min)

            # self.data_syst_ratio_dict = data_syst_ratio_dict
            # self.data_stat_ratio_dict = data_stat_ratio_dict
            if "dummy_ratio_hist" not in self:
                self.SetDummyRatioHist(self.mctot_mnv_ratio.Clone("dummy_ratio_hist"))
        if "misc_mnv_dict" in self:
            misc_mnv_ratio_dict = {}
            misc_cv_ratio_dict = {}
            misc_band_ratio_dict = {}
            for key in self.misc_mnv_dict:
                tmp_ratio_hist = self.GetRatioHist(
                    i_hist=self.misc_mnv_dict[key],
                    i_ref_hist=ref_hist,
                )
                tmp_max = self.GetHistWithErrorMax(tmp_ratio_hist)
                ratio_max = max(tmp_max, ratio_max)
                tmp_min = self.GetHistWithErrorMin(tmp_ratio_hist)
                ratio_min = min(tmp_min, ratio_min)
                misc_mnv_ratio_dict[key] = tmp_ratio_hist
                if self.misc_is_data:
                    misc_cv_ratio_dict[key], misc_band_ratio_dict[key] = self.GetDataSystAndStat(
                        i_data_hist=tmp_ratio_hist
                    )
                elif self.misc_is_mc:
                    misc_cv_ratio_dict[key], misc_band_ratio_dict[key] = self.GetMCCVAndBand(
                        i_mc_hist=tmp_ratio_hist
                    )
            if "dummy_ratio_hist" not in self:
                for key in self.misc_mnv_ratio_dict:
                    self.SetDummyRatioHist(self.misc_mnv_ratio_dict[key].Clone("dummy_ratio_hist"))
                    break

        # Now get them all evened out
        if ratio_max > 4.0:
            ratio_max = 4.0
        if ratio_max * 2 % 1.0 != 0.0:
            ratio_max = math.ceil(2 * ratio_max) / 2.0
        if ratio_min < 0.0:
            ratio_min = 0.0
        if ratio_min * 2 % 1.0 != 0.0:
            ratio_min = math.floor(2 * ratio_min) / 2.0
        if ratio_min >= ratio_max:
            ratio_min = 0.5
            ratio_max = 1.5
        ratio_max -= 0.00001
        ratio_min += 0.00001

        self.ratio_max = ratio_max
        self.ratio_min = ratio_min
        self.ratios_set = True

    def SetRatioYRange(self, i_ratio_max=-1.0, i_ratio_min=-1.0, headroom_scale=1.0):
        if not self.ratios_set:
            print(
                "PlotHist1D.SetRatioYRange: \tWARNING: ratios not set will try building them now"
            )
            self.SetRatioHists()
        ratio_max = i_ratio_max
        ratio_min = i_ratio_min
        if i_ratio_max < 0:
            if "ratio_max" not in self:
                return
            ratio_max = self.ratio_max
        if i_ratio_min < 0:
            if "ratio_min" not in self:
                return
            ratio_min = self.ratio_min

        members = inspect.getmembers(self)
        for name, value in members:
            if "ratio" not in name:
                continue
            if type(getattr(self, name)) in self.allhist_testtypes:
                getattr(self, name).SetMaximum(ratio_max * headroom_scale)
                getattr(self, name).SetMinimum(ratio_min * headroom_scale)
            if type(getattr(self, name)) == dict:
                for key in getattr(self, name):
                    if type(getattr(self, name)[key]) not in self.allhist_testtypes:
                        continue
                    getattr(self, name)[key].SetMaximum(ratio_max * headroom_scale)
                    getattr(self, name)[key].SetMinimum(ratio_min * headroom_scale)

    def GetRatioHist(self, i_hist, i_ref_hist, opts=[]):
        """
        Get the ratio hists for a given dict of hists
        Args:
            i_hist (hists): the hist you want to get ratios of
            i_ref_hist (hist): the hist you are using as a reference for the ratio
            opts (list of str): include "types" if types, "doublestack" if double stacking?
        Return:
            ratio_dict (dict of hists): output dict with same structure as the input one
        """

        ref_hist = i_ref_hist.Clone()
        ref_is_mnv = False
        if type(ref_hist) in [type(MnvH1D()), type(MnvH2D())]:
            ref_is_mnv = True
            ref_hist.ClearAllErrorBands()
        tmp_name = "%s_ratioto_%s" % (i_hist.GetName(), i_ref_hist.GetName())
        tmp_ratio = i_hist.Clone(tmp_name)
        ratio_is_mnv = False
        if type(tmp_ratio) in [type(MnvH1D()), type(MnvH2D())]:
            ratio_is_mnv = True
        if ref_is_mnv and ratio_is_mnv:
            ref_hist.AddMissingErrorBandsAndFillWithCV(tmp_ratio)
        tmp_ratio.Divide(tmp_ratio, ref_hist, 1.0, 1.0)
        tmp_ratio.SetLineWidth(2 * tmp_ratio.GetLineWidth())
        return tmp_ratio

    def GetCumulHists(self, cumultype="cumuleff"):
        """
        Makes a cumulative hist for efficiency or purity
        Args:
            type (str): which cumulant do you want
                "cumuleff" to do cumulative efficiency
                "cumulpur" to do cumulative purity
        """
        # TODO
        if "mc_mnv_dict" not in self:
            return {}

        cumul_hist_dict = {}
        for key in self.mc_mnv_dict:
            # The arg here flips the direction of cumulation, false goes from right to left
            tmp_cumul_hist = self.mc_mnv_dict[key].GetCumulative(False)
            tmp_cumul_hist.SetLineColor(self.mc_mnv_dict[key].GetFillColor())
            tmp_cumul_hist.SetFillStyle(0)
            cumul_hist_dict[key] = tmp_cumul_hist

        firstkey = list(cumul_hist_dict.keys())[0]
        cumul_sum = cumul_hist_dict[firstkey].Clone()
        for key in cumul_hist_dict:
            if firstkey:
                continue
            cumul_sum.Add(cumul_hist_dict[key])

        if cumultype == "cumuleff":
            for key in cumul_hist_dict:
                scale = 1.0 / cumul_hist_dict[key].GetBinContent(1)
                cumul_hist_dict[key].Scale(scale)
                cumul_hist_dict[key].SetMaximum(1.3)
                cumul_hist_dict[key].SetYTitle("Frac. of channel above")

            cumul_sum.Scale(1.0 / cumul_sum.GetBinContent(1))
        elif cumultype == "cumulpur":
            for key in cumul_hist_dict:
                cumul_hist_dict[key].Divide(cumul_hist_dict[key], cumul_sum, 1.0, 1.0)
                cumul_hist_dict[key].SetMaximum(1.3)
                cumul_hist_dict[key].SetYTitle("Frac. of channel to total above")
            cumul_sum.Divide(cumul_sum, cumul_sum, 1.0, 1.0)

        for key in cumul_hist_dict:
            cumul_hist_dict[key].GetXaxis().SetNdivisions(505)
            cumul_hist_dict[key].GetYaxis().SetNdivisions(507)

        cumul_sum.SetLineColor(ROOT.kP10Gray)
        cumul_sum.SetMaximum(1.3)

        return cumul_hist_dict, cumul_sum

    def GetBinFracStack(self, opts=[]):
        """
        Make a stacked hist of the ratios for the bin fraction break down. Need to have ratios set
        Args:
            opts (list): the list of opts
        """
        # TODO
        if "ratio_set" not in self:
            self.SetRatioHists()
        if self.ratio_set == False:
            self.SetRatioHists()
        if "mc_mnv_ratio_dict" not in self:
            return False
        binfrac_stack = self.MakeStack(i_hist_dict=self.mc_mnv_ratio_dict, opts=[])
        return binfrac_stack

    def DrawDummyHistOnPad(self, i_pad):
        """
        Hack to be able to draw something on all the pads
        """
        i_pad.cd()
        i_pad.SetLogx(0)
        if self.x_logx:
            i_pad.SetLogx()
        #     self.dummy_hist.GetXaxis().SetLabelSize(self.axislabel_size * 0.7)
        # else:
        #     self.dummy_hist.GetXaxis().SetLabelSize(self.axislabel_size)
        i_pad.SetLogy(0)
        if self.x_logy:
            i_pad.SetLogy()
        #     self.dummy_hist.GetYaxis().SetLabelSize(self.axislabel_size * 0.7)
        # else:
        #     self.dummy_hist.GetYaxis().SetLabelSize(self.axislabel_size)
        i_pad.Draw()
        self.dummy_hist.Draw("axis")
        return i_pad

    def DrawHistsOnPad(self, i_pad, opts=[]):
        """
        Draw the histograms on a given pad

        Args:
            i_pad (TPad or TCanvas): pad to draw the hist on
            opts (list of str): options e.g. nodata, nomc, nomisc
        """
        self.end_error_size = 12.0
        ROOT.gStyle.SetEndErrorSize(self.end_error_size)
        dodata = False
        docompdata = False
        domc = False
        domctot = False
        dobreakdown = False
        domisc = False
        if "nodata" not in opts and "data_mnv_dict" in self:
            dodata = True
            if "docompdata" in opts:
                docompdata = True
        if "nomc" not in opts and "mc_mnv_dict" in self:
            domc = True
            if "nobreakdown" not in opts:
                dobreakdown = True
                # if not self.stacks_set:
                #     self.SetStacks()
            elif "mctot_mnv" in self:
                domctot = True
            if "domctot" in opts and "mctot_mnv" in self:
                domctot = True
        if "domisc" in opts and "misc_mnv_dict" in self:
            domisc = True

        i_pad.cd()
        i_pad.SetLogx(0)
        if self.x_logx:
            i_pad.SetLogx()
        i_pad.SetLogy(0)
        if self.x_logy:
            i_pad.SetLogy()
        i_pad.Draw()

        first_hist = True
        self.dummy_hist.Draw("axis")

        if domc:
            if dobreakdown and self.stacks_set:
                if "unstack" in opts:
                    self.mc_stack_nofill.Draw("9 nostack noclear ][ same")
                else:
                    self.mc_stack.Draw("9 hist ][ same")
            if domctot:
                if "mctot_cv" not in self:
                    self.mctot_cv, self.mctot_band = self.GetMCCVAndBand(self.mctot_mnv)
                self.mctot_cv.Draw("9 hist ][ same")
                self.mctot_band.Draw("9 E2 ][ same")

        if domisc:
            for key in self.misc_mnv_dict:
                self.misc_mnv_dict.Draw("9 hist ][ same")
        if dodata:
            # Your first data should be the main one, so it goes on top
            if docompdata:
                for key in reversed(list(self.data_syst_dict.keys())):
                    self.data_stat_dict[key].Draw("9 E1 X0 same")
                    self.data_syst_dict[key].Draw("9 E1 X0 same")
                    first_data = False
            else:
                self.data_stat_dict[list(self.data_stat_dict.keys())[0]].Draw("9 E1 X0 same")
                self.data_syst_dict[list(self.data_syst_dict.keys())[0]].Draw("9 E1 X0 same")
        self.dummy_hist.Draw("axis same")
        self.DrawTextsOnPad(i_pad, opts)
        return i_pad

    def DrawTextsOnPad(self, i_pad, opts):
        self.binrange_is_drawn = False
        if "dobinrange" in opts:
            # if 'binrange_latex' not in self and 'range_string' in self:
            #     self.SetStringsOnPad()
            binrange_xpos = 1.0 - (i_pad.GetRightMargin()) - 0.01
            binrange_ypos = 1.0 - (i_pad.GetTopMargin()) - 0.01
            if "binrange_latex" in self:
                self.binrange_is_drawn = True
                self.binrange_latex.DrawLatex(
                    binrange_xpos,
                    binrange_ypos,
                    self.binrange_latex.GetTitle(),
                )
        self.scale_is_drawn = False
        if "doscale" in opts:
            scale_xpos = 1.0 - (i_pad.GetRightMargin()) - 0.01
            scale_ypos = 1.0 - (i_pad.GetTopMargin()) - 0.052
            if self.binrange_is_drawn:
                # scale_ypos = binrange_ypos - 0.5* self.multip_latex.GetTextSize() - 0.5 * self.binrange_latex.GetTextSize() - 0.01
                scale_ypos = binrange_ypos - 1.0 * self.binrange_latex.GetTextSize() - 0.01
            if "multip_latex" in self:
                self.multip_latex.DrawLatex(scale_xpos, scale_ypos, self.multip_latex.GetTitle())
                self.scale_is_drawn = True

    def DrawDummyRatioOnPad(self, i_pad):
        """
        Hack to be able to draw something on all the pads
        """
        if "ref_hist" not in self:
            print(
                "PlotHist1D.DrawDummyRatioOnPad \tWARNING: tried to draw a ratio with no ref_hist set. Returning the pad I got."
            )
            return i_pad
        if not self.ratios_set:
            print(
                "PlotHist1D.DrawDummyRatioOnPad: \tWARNING: ratios not set will try building them now"
            )
            self.SetRatioHists()
        i_pad.cd()
        i_pad.SetLogx(0)
        i_pad.SetLogy(0)
        if self.x_logx:
            i_pad.SetLogx()
        #     self.dummy_ratio_hist.GetXaxis().SetLabelSize(self.axislabel_size * 0.7)
        # else:
        #     self.dummy_ratio_hist.GetXaxis().SetLabelSize(self.axislabel_size)
        # self.dummy_ratio_hist.GetYaxis().SetLabelSize(self.axislabel_size)
        i_pad.Draw()
        self.dummy_ratio_hist.Draw("axis")

        return i_pad

    def DrawRatiosOnPad(self, i_pad, opts=[]):
        """
        Draw the histograms on a given pad

        Args:
            opts (list of str): options e.g. nodata, nomc, nomisc
        """
        if "ref_hist" not in self:
            print(
                "PlotHist1D.DrawRatiosOnPad \tWARNING: tried to draw a ratio with no ref_hist set. Returning the pad I got."
            )
            return i_pad
        if not self.ratios_set:
            print(
                "PlotHist1D.DrawRatiosOnPad: \tWARNING: ratios not set will try building them now"
            )
            self.SetRatioHists()
        self.end_error_size = 12.0
        ROOT.gStyle.SetEndErrorSize(self.end_error_size)

        dodata = False
        docompdata = False
        domc = False
        dobreakdown = False
        dodoublestack = False
        domisc = False
        if "nodata" not in opts and "data_mnv_ratio_dict" in self:
            dodata = True
            if "docompdata" in opts:
                docompdata = True
        if "nomc" not in opts and "mc_mnv_ratio_dict" in self:
            domc = True
            if "nobreakdown" not in opts:
                dobreakdown = True
            if "dodoublestack" in opts and "mc_ratio_doublestack_dict" in self:
                dodoublestack = True
        if "domisc" in opts and "misc_mnv_dict" in self:
            domisc = True

        i_pad.cd()
        i_pad.Draw()
        # self.dummy_ratio_hist.SetMinimum(0.0001)
        # self.dummy_ratio_hist.SetMaximum(2.0)
        self.dummy_ratio_hist.Draw("axis")
        # self.ref_ratio_band.Draw("axis same")
        self.ref_ratio_band.Draw("%s same ][" % (self.ref_ratio_band_drawopts))
        self.ref_ratio_line.Draw("%s same ][" % (self.ref_ratio_line_drawopts))
        if domc:
            if dobreakdown:
                if "dodoublestack" in opts:
                    for key in self.mc_ratio_doublestack_dict:
                        self.mc_ratio_doublestack_dict[key].Draw("9 hist noclear ][ same")
                else:
                    for key in reversed(list(self.mc_mnv_ratio_dict.keys())):
                        self.mc_mnv_ratio_dict[key].Draw("9 hist same")
            if self.ref_histtype != "mc":
                self.mctot_band_ratio.Draw("9 E2 ][ same")
                self.mctot_cv_ratio.Draw("9 hist ][ same")

        if domisc:
            for key in self.misc_mnv_ratio_dict:
                self.misc_mnv_dict[key].Draw("9 hist ][ same")

        if dodata:
            # first_data = True
            # Your first data should be the main one, so it goes on top
            if docompdata:
                for key in reversed(list(self.data_syst_ratio_dict.keys())):
                    self.data_stat_ratio_dict[key].Draw("9 E1 X0 same")
                    self.data_syst_ratio_dict[key].Draw("9 E1 X0 same")
            else:
                self.data_stat_ratio_dict[list(self.data_stat_ratio_dict.keys())[0]].Draw(
                    "9 E1 X0 same"
                )
                self.data_syst_ratio_dict[list(self.data_syst_ratio_dict.keys())[0]].Draw(
                    "9 E1 X0 same"
                )
        self.dummy_ratio_hist.Draw("axis same")
        self.binrange_is_drawn = False
        if "dobinrange" in opts:
            # if 'binrange_latex' not in self and 'range_string' in self:
            #     self.SetStringsOnPad()
            binrange_xpos = 1.0 - (i_pad.GetRightMargin()) - 0.01
            binrange_ypos = 1.0 - (i_pad.GetTopMargin()) - 0.01
            if "binrange_latex" in self:
                self.binrange_is_drawn = True
                self.binrange_latex.DrawLatex(
                    binrange_xpos,
                    binrange_ypos,
                    self.binrange_latex.GetTitle(),
                )
        self.scale_is_drawn = False
        # if "doscale" in opts:
        #     scale_xpos = 1.-(i_pad.GetRightMargin())-0.01
        #     scale_ypos = 1.-(i_pad.GetTopMargin())-0.052
        #     if self.binrange_is_drawn:
        #         # scale_ypos = binrange_ypos - 0.5* self.multip_latex.GetTextSize() - 0.5 * self.binrange_latex.GetTextSize() - 0.01
        #         scale_ypos = binrange_ypos -  1.0 * self.binrange_latex.GetTextSize() - 0.01
        #     if 'multip_latex' in self:
        #         self.multip_latex.DrawLatex(scale_xpos,scale_ypos, self.multip_latex.GetTitle())
        #         self.scale_is_drawn = True
        # i_pad.Modified()
        # i_pad.Update()

        # TODO: need to do this?
        return i_pad

    def DrawHistsAndRatioOnCanvas(self, hist_opts=[], ratio_opts=[]):
        """
        Print 1D hists and ratios out
        """
        canvas_name = self.MakeUniqueCanvasName()
        canvas_title = "title"

        canvas = ROOT.TCanvas(canvas_name, canvas_title, 3200, 2700)
        self.increment_canvas()

        # This is all necessary to get things sized right
        ratio_frac = 0.3
        self.canvas_leftmarg = 0.09
        self.canvas_rightmarg = 0.025
        self.canvas_topmarg = 0.05
        self.canvas_bottommarg = ratio_frac

        # The top and bottom pads
        top = ROOT.TPad("hist%02d" % self.canvas_counter, "hist", 0, ratio_frac, 1.0, 1.0)
        top.SetRightMargin(self.canvas_rightmarg)
        top.SetLeftMargin(self.canvas_leftmarg)
        top.SetBottomMargin(0)
        top.SetTopMargin(self.canvas_topmarg)
        top.SetFrameLineWidth(1)
        canvas.cd()
        top.Draw()
        bottom = ROOT.TPad("Ratio%02d" % self.canvas_counter, "Ratio", 0, 0, 1.0, ratio_frac)
        bottom.SetRightMargin(self.canvas_rightmarg)
        bottom.SetLeftMargin(self.canvas_leftmarg)
        bottom.SetBottomMargin(self.canvas_bottommarg)
        bottom.SetTopMargin(0)
        bottom.SetFrameLineWidth(1)
        canvas.cd()
        bottom.Draw()

        # Useful for scaling labels
        bottom_area = bottom.GetWNDC() * bottom.GetHNDC()
        top_area = top.GetWNDC() * top.GetHNDC()
        pads_area_scale = top_area / bottom_area

        # TODO un hardcode these numbers?
        axislabel_size = 0.05
        axistitle_size = 0.07
        self.SetHistTexts(
            i_axislabel_size=axislabel_size,
            i_axistitle_size=axistitle_size,
            x_ndivs=504,
            y_ndivs=504,
        )
        self.SetRatioTexts(
            i_axislabel_size=axislabel_size * pads_area_scale,
            i_axistitle_size=axistitle_size * pads_area_scale,
            x_ndivs=504,
            y_ndivs=504,
        )
        self.dummy_ratio_hist.GetYaxis().SetTitle("Data/MC")

        y_axistitle_offset = 0.55
        x_axistitle_offset = 0.8
        self.dummy_hist.GetYaxis().SetTitleOffset(y_axistitle_offset)
        self.dummy_hist.GetXaxis().SetTitleOffset(x_axistitle_offset)
        self.dummy_ratio_hist.GetYaxis().SetTitleOffset(y_axistitle_offset / pads_area_scale)
        self.dummy_ratio_hist.GetXaxis().SetTitleOffset(x_axistitle_offset)

        self.SetMaximum(value=self.GetPadMax())
        self.SetMinimum(value=self.GetPadMax() * 0.0001)
        self.SetRatioYRange()
        # First draw the dummies (maybe voodoo to deal with stacks in python garbage collection)
        top.cd()
        top.Draw()
        top = self.DrawDummyHistOnPad(i_pad=top)
        top.Modified()
        bottom.cd()
        bottom.Draw()
        bottom = self.DrawDummyRatioOnPad(i_pad=bottom)
        bottom.Modified()

        top.cd()
        top.Draw()
        top = self.DrawHistsOnPad(
            i_pad=top,
            opts=hist_opts,
        )
        # TODO legend, other texts
        top.Modified()
        # top.Update()

        bottom.cd()
        bottom.Draw()
        bottom = self.DrawRatiosOnPad(
            i_pad=bottom,
        )
        bottom.Modified()
        # bottom.Update()

        # top.cd()

        canvas.cd()
        canvas.Draw()
        # canvas.Modified()
        # canvas.Update()
        outname = str("ratio_test%03d_%s.pdf" % (self.canvas_counter, self.x_shortname))
        if "base_outname" in self:
            outname = str(
                "%s_ratio_%03d_%s.pdf" % (self.base_outname, self.canvas_counter, self.x_shortname)
            )
        # TODO do i need to do this clean up manually?
        canvas.Print(outname)

        top.Clear()
        top.Modified()
        top.Update()

        bottom.Clear()
        bottom.Modified()
        bottom.Update()

        canvas.cd()
        canvas.Clear()
        canvas.Modified()
        canvas.Update()

        del top, bottom
        del canvas

    def SetRangeString(self, i_range_str):
        """
        Sets the bin range string for panel plots

        Args:
            i_range_str (str): the string you put in
        Returns:
            None (sets member attr for tlatex of bin range and rangestring)
        """
        self.range_string = i_range_str
        # TODO: set the tlatex up for this too?

    def SetStringsOnPad(
        self,
        i_range_str="",
        i_multip_str="",
        range_textsize=0.025,
        multip_textsize=0.03,
    ):
        if i_range_str != "":
            self.SetRangeString(i_range_str)
        if i_multip_str != "":
            self.multip_str = i_multip_str

        if "range_string" in self and "binrange_latex" not in self:
            binrange_latex = ROOT.TLatex()
            binrange_latex.SetTextAlign(33)  # top right
            binrange_latex.SetNDC()
            binrange_latex.SetTextFont(42)
            binrange_latex.SetTextSize(range_textsize)
            binrange_latex.SetTitle(self.range_string)
            self.binrange_latex = binrange_latex
            self.binrange_is_drawn = False
        elif "binrange_latex" in self and range_textsize != 0.025:
            self.binrange_latex.SetTextSize(range_textsize)
        if "multip_string" in self and "multip_latex" not in self:
            multip_latex = ROOT.TLatex()
            multip_latex.SetTextAlign(33)
            multip_latex.SetNDC()
            multip_latex.SetTextFont(52)
            multip_latex.SetTextSize(multip_textsize)
            multip_latex.SetTitle(self.multip_string)
            self.multip_latex = multip_latex
            self.scale_is_drawn = False
        elif "multip_latex" in self and multip_textsize != 0.03:
            self.multip_latex.SetTextSize(multip_textsize)


class PlotHist2D(PlotHist):
    def __init__(self, i_hist_dict, title="", i_varinfo_dict={}, opts=[]):
        print("PlotHist2D: \tMaking a 2D hist")
        super().__init__(
            i_hist_dict=i_hist_dict,
            title=title,
            i_varinfo_dict=i_varinfo_dict,
            opts=opts,
        )
        self.CheckBins(i_hist_dict)

        # TODO maybe do something with this?
        self.opts_panelproj = opts
        self.opts_totalproj = opts

        # Useful check val to see if global scaling has been done already multiple times
        self.panelsarescaled = False

        if self.x_info_set and self.y_info_set and self.xy_info_set:
            self.varinfo_set = True

        if "no1D" not in opts:
            for axis in ["x", "y"]:
                self.SetPanelProjPlotHist1DList(axis=axis)
            self.SetTotalProjPlotHist1Ds()
            self.SetGridCanvas()
            scale_opts = []
            do_maxpad = False
            do_dataareascale = False
            if "maxpad" in opts:
                do_maxpad = True
                scale_opts.append("maxpad")
            if "dataareascale" in opts:
                do_dataareascale = True
                scale_opts.append("dataareascale")
            if len(scale_opts) != 0:
                scale_opts.append("multipstring")
                for axis in ["x", "y"]:
                    self.RescalePanelPadsHists(
                        axis=axis,
                        do_maxpad=do_maxpad,
                        do_dataareascale=do_dataareascale,
                        opts=scale_opts,
                    )
                # self.RescalePanelPadsHists(
                #     do_maxpad=do_maxpad,
                #     do_dataareascale=do_dataareascale,
                #     opts=scale_opts,
                # )
            self.do_ratio = False
            if "noratio" not in opts:
                self.do_ratio = True
                self.totalprojx_plothist1d.SetRatioHists()
                self.totalprojx_plothist1d.SetRatioHists()
                for plothist1d in self.panelprojx_plothist1d_list:
                    plothist1d.SetRatioHists()
                for plothist1d in self.panelprojy_plothist1d_list:
                    plothist1d.SetRatioHists()
                self.RescalePanelPadsRatios_old()
                for axis in self.panelproj_plothist1d_axisdict:
                    for plothist1d in self.panelproj_plothist1d_axisdict[axis]:
                        plothist1d.SetRatioHists()
                    self.RescalePanelPadsRatios(axis=axis)

    def SetPanelProjHists(self):
        """
        Sets member attr for the hist dicts for panels in both x and y projections. Remember these are not width normalized at all
        """

        # print("PlotHist2D.SetPanelProjHists(): \tSetting the list of dicts for projections of hists for each panel")
        panelprojx_inputdict = {}
        panelprojy_inputdict = {}
        # First do data
        if "data_mnv_dict" in self:
            data_mnv_panelprojx_dict = {}
            data_mnv_panelprojy_dict = {}
            for key in self.data_mnv_dict:
                tmp_hist = self.data_mnv_dict[key].Clone()
                # tmp_hist.Print()
                tmp_projx_list, tmp_projy_list = self.GetPanelProjHists(tmp_hist)
                data_mnv_panelprojx_dict[key] = tmp_projx_list
                data_mnv_panelprojy_dict[key] = tmp_projy_list
            # self.data_mnv_panelprojx_dict = data_mnv_panelprojx_dict
            # self.data_mnv_panelprojy_dict = data_mnv_panelprojy_dict
            panelprojx_inputdict["data"] = data_mnv_panelprojx_dict
            panelprojy_inputdict["data"] = data_mnv_panelprojy_dict
        # Now do MC, including "mctot"
        if "mc_mnv_dict" in self:
            mc_mnv_panelprojx_dict = {}
            mc_mnv_panelprojy_dict = {}
            for key in self.mc_mnv_dict:
                tmp_hist = self.mc_mnv_dict[key].Clone()
                # tmp_hist.Print()
                tmp_projx_list, tmp_projy_list = self.GetPanelProjHists(tmp_hist)
                mc_mnv_panelprojx_dict[key] = tmp_projx_list
                mc_mnv_panelprojy_dict[key] = tmp_projy_list
            self.mc_mnv_panelprojx_dict = mc_mnv_panelprojx_dict
            self.mc_mnv_panelprojy_dict = mc_mnv_panelprojy_dict
        if "mctot_mnv" in self:
            mctot_mnv_panelprojx_list, mctot_mnv_panelprojy_list = self.GetPanelProjHists(
                self.mctot_mnv
            )
            mc_mnv_panelprojx_dict["mctot"] = mctot_mnv_panelprojx_list
            mc_mnv_panelprojy_dict["mctot"] = mctot_mnv_panelprojy_list
            panelprojx_inputdict["mc"] = mc_mnv_panelprojx_dict
            panelprojy_inputdict["mc"] = mc_mnv_panelprojy_dict

        # Now do any miscellaneous hists
        if "misc_mnv_dict" in self:
            misc_mnv_panelprojx_dict = {}
            misc_mnv_panelprojy_dict = {}
            for key in self.misc_mnv_dict:
                tmp_hist = self.misc_mnv_dict[key].Clone()
                tmp_projx_list, tmp_projy_list = self.GetPanelProjHists(tmp_hist)
                misc_mnv_panelprojx_dict[key] = tmp_projx_list
                misc_mnv_panelprojy_dict[key] = tmp_projy_list
            self.misc_mnv_panelprojx_dict = misc_mnv_panelprojx_dict
            self.misc_mnv_panelprojy_dict = misc_mnv_panelprojy_dict
            panelprojx_inputdict["misc"] = misc_mnv_panelprojx_dict
            panelprojy_inputdict["misc"] = misc_mnv_panelprojy_dict

        # Now do the reference hist
        if "ref_hist" in self:
            ref_hist_panelprojx_list, ref_hist_panelprojy_list = self.GetPanelProjHists(
                self.ref_hist
            )
            panelprojx_inputdict["ref"] = ref_hist_panelprojx_list
            panelprojy_inputdict["ref"] = ref_hist_panelprojy_list

        # Now invert the proj dicts so you get a list of dicts to use as input for PlotHist1D's
        panelprojx_inputdict_list = []
        for ybin in range(self.n_ybins):
            tmp_dict = {}
            for datamc in panelprojx_inputdict:
                if datamc not in tmp_dict:
                    tmp_dict[datamc] = {}
                if datamc == "ref":
                    tmp_dict[datamc] = panelprojx_inputdict[datamc][ybin]
                    continue
                for key in panelprojx_inputdict[datamc]:
                    tmp_dict[datamc][key] = panelprojx_inputdict[datamc][key][ybin]
            panelprojx_inputdict_list.append(tmp_dict)

        panelprojy_inputdict_list = []
        for xbin in range(self.n_xbins):
            tmp_dict = {}
            for datamc in panelprojy_inputdict:
                if datamc not in tmp_dict:
                    tmp_dict[datamc] = {}
                if datamc == "ref":
                    tmp_dict[datamc] = panelprojy_inputdict[datamc][xbin]
                    continue
                for key in panelprojy_inputdict[datamc]:
                    tmp_dict[datamc][key] = panelprojy_inputdict[datamc][key][xbin]
            panelprojy_inputdict_list.append(tmp_dict)

        self.panelprojx_inputdict_list = panelprojx_inputdict_list
        self.panelprojy_inputdict_list = panelprojy_inputdict_list

    def GetPanelProjHists(self, i_hist):
        """
        Make the projections for the panel plot

        Args:
            i_hist (hist)
        Return:
            two lists TODO
        """
        # print("PlotHist2D.GetPanelProjHists(): \tMaking the panel projections for hist %s"%i_hist.GetName())
        x_hist_list = []
        y_hist_list = []
        x_rangestring_list = []
        y_rangestring_list = []
        x_binwidth_list = []
        y_binwidth_list = []
        hist = i_hist.Clone()
        hist.Scale(1.0, "width")
        tmp_title = hist.GetTitle()
        for i in range(1, hist.GetNbinsY() + 1):
            tmp_proj_name = "%s_projX_%s" % (
                hist.GetName().replace("h2D", "h"),
                str(i),
            )
            tmp_proj = hist.ProjectionX(tmp_proj_name, i, i)
            # TODO not sure I need this
            # tmp_proj.SetTitle(tmp_title)
            # tmp_proj.GetXaxis().SetTitle(self.x_title)
            # tmp_proj.GetXaxis().CenterTitle()
            # tmp_proj.GetYaxis().SetTitle(self.xy_vert_title)
            # tmp_proj.GetYaxis().CenterTitle()
            tmp_proj.SetLineColor(hist.GetLineColor())
            tmp_proj.SetLineStyle(hist.GetLineStyle())
            tmp_proj.SetLineWidth(hist.GetLineWidth())
            tmp_proj.SetFillColor(hist.GetFillColor())
            tmp_proj.SetFillStyle(hist.GetFillStyle())
            tmp_proj.SetMarkerStyle(hist.GetMarkerStyle())
            tmp_proj.SetMarkerSize(hist.GetMarkerSize())
            tmp_proj.SetMarkerColor(hist.GetMarkerColor())

            x_hist_list.append(tmp_proj)
            upedge = hist.GetYaxis().GetBinUpEdge(i)
            loedge = hist.GetYaxis().GetBinLowEdge(i)
            tmp_range_string = "{min} < {var} < {max}".format(
                min=round(loedge, 4), var=self.y_title, max=round(upedge, 4)
            )
            x_rangestring_list.append(tmp_range_string)
            x_binwidth_list.append(upedge - loedge)

        for i in range(1, hist.GetNbinsX() + 1):
            tmp_proj_name = "%s_projY_%s" % (
                hist.GetName().replace("h2D", "h"),
                str(i),
            )
            tmp_proj = hist.ProjectionY(tmp_proj_name, i, i)

            # TODO not sure I need this
            # tmp_proj.SetTitle(tmp_title)
            # tmp_proj.GetXaxis().SetTitle(self.y_title)
            # tmp_proj.GetXaxis().CenterTitle()
            # tmp_proj.GetYaxis().SetTitle(self.xy_vert_title)
            # tmp_proj.GetYaxis().CenterTitle()
            tmp_proj.SetLineColor(hist.GetLineColor())
            tmp_proj.SetLineStyle(hist.GetLineStyle())
            tmp_proj.SetLineWidth(hist.GetLineWidth())
            tmp_proj.SetFillColor(hist.GetFillColor())
            tmp_proj.SetFillStyle(hist.GetFillStyle())
            tmp_proj.SetMarkerStyle(hist.GetMarkerStyle())
            tmp_proj.SetMarkerSize(hist.GetMarkerSize())
            tmp_proj.SetMarkerColor(hist.GetMarkerColor())

            y_hist_list.append(tmp_proj)
            upedge = hist.GetXaxis().GetBinUpEdge(i)
            loedge = hist.GetXaxis().GetBinLowEdge(i)
            tmp_range_string = "{min} < {var} < {max}".format(
                min=round(loedge, 4), var=self.x_title, max=round(upedge, 4)
            )
            y_rangestring_list.append(tmp_range_string)
            y_binwidth_list.append(upedge - loedge)
        if "x_rangestring_list" not in self:
            self.x_rangestring_list = x_rangestring_list
        if "y_rangestring_list" not in self:
            self.y_rangestring_list = y_rangestring_list
        if "x_binwidth_list" not in self:
            self.x_binwidth_list = x_binwidth_list
        if "y_binwidth_list" not in self:
            self.y_binwidth_list = y_binwidth_list
        return x_hist_list, y_hist_list

    def SetTotalProjHists(self):
        """
        Set the member total projection hists
        """
        # print("Plot2D.SetTotalProjHists(): \tSetting the list of dicts for total projections of hists")
        totalprojx_inputdict = {}
        totalprojy_inputdict = {}

        if "data_mnv_dict" in self:
            data_mnv_totalprojx_dict = {}
            data_mnv_totalprojy_dict = {}
            for key in self.data_mnv_dict:
                tmp_hist = self.data_mnv_dict[key].Clone()
                tmp_projx, tmp_projy = self.GetTotalProjHists(tmp_hist)
                data_mnv_totalprojx_dict[key] = tmp_projx
                data_mnv_totalprojy_dict[key] = tmp_projy
            self.data_mnv_totalprojx_dict = data_mnv_totalprojx_dict
            self.data_mnv_totalprojy_dict = data_mnv_totalprojy_dict
            totalprojx_inputdict["data"] = data_mnv_totalprojx_dict
            totalprojy_inputdict["data"] = data_mnv_totalprojy_dict
        if "mc_mnv_dict" in self:
            mc_mnv_totalprojx_dict = {}
            mc_mnv_totalprojy_dict = {}
            for key in self.mc_mnv_dict:
                tmp_hist = self.mc_mnv_dict[key].Clone()
                tmp_projx_list, tmp_projy_list = self.GetTotalProjHists(tmp_hist)
                mc_mnv_totalprojx_dict[key] = tmp_projx_list
                mc_mnv_totalprojy_dict[key] = tmp_projy_list
            self.mc_mnv_totalprojx_dict = mc_mnv_totalprojx_dict
            self.mc_mnv_totalprojy_dict = mc_mnv_totalprojy_dict
            mctot_mnv_totalprojx_list, mctot_mnv_totalprojy_list = self.GetTotalProjHists(
                self.mctot_mnv
            )
            mc_mnv_totalprojx_dict["mctot"] = mctot_mnv_totalprojx_list
            mc_mnv_totalprojy_dict["mctot"] = mctot_mnv_totalprojy_list
            totalprojx_inputdict["mc"] = mc_mnv_totalprojx_dict
            totalprojy_inputdict["mc"] = mc_mnv_totalprojy_dict

        if "misc_mnv_dict" in self:
            misc_mnv_totalprojx_dict = {}
            misc_mnv_totalprojy_dict = {}
            for key in self.misc_mnv_dict:
                tmp_hist = self.misc_mnv_dict[key].Clone()
                tmp_projx_list, tmp_projy_list = self.GetTotalProjHists(tmp_hist)
                misc_mnv_totalprojx_dict[key] = tmp_projx_list
                misc_mnv_totalprojy_dict[key] = tmp_projy_list
            self.misc_mnv_totalprojx_dict = misc_mnv_totalprojx_dict
            self.misc_mnv_totalprojy_dict = misc_mnv_totalprojy_dict
            totalprojx_inputdict["mc"] = misc_mnv_totalprojx_dict
            totalprojy_inputdict["mc"] = misc_mnv_totalprojy_dict

        if "ref_hist" in self:
            ref_hist_totalprojx_list, ref_hist_totalprojy_list = self.GetTotalProjHists(
                self.ref_hist
            )
            totalprojx_inputdict["ref"] = ref_hist_totalprojx_list
            totalprojy_inputdict["ref"] = ref_hist_totalprojy_list

        self.totalprojx_inputdict = totalprojx_inputdict
        self.totalprojy_inputdict = totalprojy_inputdict

    def GetTotalProjHists(self, i_hist):
        """
        Make the projections for the panel plot
        """
        # print("PlotHist2D.GetTotalProjHists(): \tNow making the total projections of hist %s"%i_hist.GetName())
        hist = i_hist.Clone()
        tmp_projx = hist.ProjectionX(
            "%s_TotalProjX_%s" % (hist.GetName().replace("h2D", "h"), self.x_shortname),
            0,
            -1,
        )
        tmp_projx.SetTitle(hist.GetTitle())
        tmp_projx.GetXaxis().SetTitle(self.y_title)
        tmp_projx.GetXaxis().CenterTitle()
        tmp_projx.GetYaxis().SetTitle(self.y_vert_title)
        tmp_projx.GetYaxis().CenterTitle()

        tmp_projy = hist.ProjectionY(
            "%s_TotalProjY_%s" % (hist.GetName().replace("h2D", "h"), self.y_shortname),
            0,
            -1,
        )
        tmp_projy.SetTitle(hist.GetTitle())
        tmp_projx.GetXaxis().SetTitle(self.x_title)
        tmp_projx.GetXaxis().CenterTitle()
        tmp_projx.GetYaxis().SetTitle(self.x_vert_title)
        tmp_projx.GetYaxis().CenterTitle()
        return tmp_projx, tmp_projy

    def RescalePanelPadsHists(
        self, axis="x", do_maxpad=True, do_dataareascale=False, i_proj_scales=[], opts=[]
    ):
        if do_dataareascale or "dataareascale" in opts:
            print("WARNING: areascale not set up")

        if "panels_arescaled_dict" not in self:
            self.panels_arescaled_dict = {}
        if axis not in self.panels_arescaled_dict:
            self.panels_arescaled_dict[axis] = False
        # if axis == "y":
        #     panelproj_plothist1d_list = self.panelprojy_plothist1d_list
        # else:  # if axis == "x":
        #     panelproj_plothist1d_list = self.panelprojx_plothist1d_list

        if "undomaxpad" in opts and self.panels_arescaled_dict[axis]:
            # for i in range(len(panelproj_plothist1d_list)):
            for i in range(len(self.panelproj_plothist1d_axisdict[axis])):
                # panelproj_plothist1d_list[i].Scale(
                #     value= 1.0 / self.projpanel_scales_dict[i]
                # )
                # panelproj_plothist1d_list[i].Scale(opts=["undo"])
                self.panelproj_plothist1d_axisdict[axis][i].Scale(opts=["undo"])
                self.projpanel_scales_dict[i] = 1.0
            self.panels_arescaled_dict[axis] = False

        # Now get the new global max
        global_max = 0.0
        for plothist1d in self.panelproj_plothist1d_axisdict[axis]:
            tmp_max = plothist1d.GetPadMax()
            global_max = max(tmp_max, global_max)
        if global_max == 0.0:
            global_max = 1.0
        if "panelproj_globalmax_dict" not in self:
            self.panelproj_globalmax_dict = {}
        self.panelproj_globalmax_dict[axis] = global_max

        pad_scales = []
        scale_opts = opts[:]
        if len(i_proj_scales) == len(self.panelproj_plothist1d_axisdict[axis]):
            has_scale = False
            for scale in i_proj_scales:
                if scale != 1.0:
                    has_scale = True
                if scale <= 0.0:
                    has_scale = False
                    break
            if not has_scale:
                return
            if self.panels_arescaled_dict[axis]:
                self.RescalePanelPadsHists(axis=axis, opts=["undomaxpad"])
            pad_scales = i_proj_scales
            # scale_opts.append("multipstring")

        if do_maxpad or "maxpad" in opts and not self.panels_arescaled_dict[axis]:
            if "maxpad" in scale_opts:
                scale_opts.remove("maxpad")
            pad_scales = []
            for plothist1d in self.panelproj_plothist1d_axisdict[axis]:
                tmp_pad_max = plothist1d.GetPadMax()
                tmp_pad_scale = 1.0
                if tmp_pad_max > 0:
                    tmp_pad_scale = eval(
                        "{:.{p}g}".format(global_max / tmp_pad_max, p=3)
                    )  # This shortens it to 3 sigfigs?
                pad_scales.append(tmp_pad_scale)
                # This will scale by that and make a multiplier string
                # plothist1d.Scale(value=tmp_pad_scale, multipstring=True)
            # scale_opts.append("mutlipstring")
        # Now scale
        for i in range(len(self.panelproj_plothist1d_axisdict[axis])):
            self.panelproj_plothist1d_axisdict[axis][i].Scale(value=pad_scales[i], opts=scale_opts)

        total_padscales = []
        for plothist1d in self.panelproj_plothist1d_axisdict[axis]:
            # plothist1d.SetMaximum(value=global_max, headroom_scale=1.2)
            plothist1d.SetMaximum(value=global_max)
            plothist1d.SetMinimum(value=global_max * 0.0001)
            total_padscales.append(plothist1d.GetScale())
        if "projpanel_arescaled_dict" not in self:
            self.panels_arescaled_dict = {}
        self.panels_arescaled_dict[axis] = True
        if "projpanel_scales_dict" not in self:
            self.projpanel_scales_dict = {}
        self.projpanel_scales_dict[axis] = total_padscales

    # def RescalePanelPadsHists(
    #     self, axis = "x", do_maxpad=True, do_dataareascale=False, i_projx_scales=[], i_projy_scales=[], opts=[]
    # ):
    #     """
    #     Scale all the plothist1ds for the panel plot

    #     Args:
    #         do_maxpad (bool): use the panel with the largest max and scale other pads to match
    #         do_dataareascale (bool): area scale the mc in each panel to the data in that panel
    #         opts (list of str): use opts like those used in PlotHist1D.Scale, but separated as list? TODO

    #     Returns:
    #         None
    #     """
    #     # print("PlotHist2D.RescalePanelPads: Scaling all pads")

    #     # TODO, will need to find new x and y max after this

    #     # Reset the global maxes
    #     projy_global_max = 0.0
    #     for plothist1d in self.panelprojy_plothist1d_list:
    #         tmp_max = plothist1d.GetPadMax()
    #         projy_global_max = max(tmp_max, projy_global_max)
    #     if projy_global_max == 0.0:
    #         projy_global_max = 1.0
    #     self.projy_global_max = projy_global_max

    #     projx_global_max = 0.0
    #     for plothist1d in self.panelprojx_plothist1d_list:
    #         tmp_max = plothist1d.GetPadMax()
    #         projx_global_max = max(tmp_max, projx_global_max)
    #     if projx_global_max == 0.0:
    #         projx_global_max = 1.0
    #     self.projx_global_max = projx_global_max

    #     if do_maxpad or "maxpad" in opts and not self.panelsarescaled:
    #         projy_pad_scales = []
    #         for plothist1d in self.panelprojy_plothist1d_list:
    #             tmp_pad_max = plothist1d.GetPadMax()
    #             tmp_pad_scale = 1.0
    #             if tmp_pad_max > 0:
    #                 tmp_pad_scale = eval(
    #                     "{:.{p}g}".format(self.projy_global_max / tmp_pad_max, p=3)
    #                 )  # This shortens it to 3 sigfigs?
    #             # This will scale by that and make a multiplier string
    #             # plothist1d.Scale(value=tmp_pad_scale, multipstring=True)
    #             plothist1d.Scale(value=tmp_pad_scale, opts=["mutlipstring"])
    #             projy_pad_scales.append(tmp_pad_scale)
    #             plothist1d.SetMaximum(value=self.projy_global_max, headroom_scale=1.2)
    #             plothist1d.SetMinimum(value=self.projy_global_max * 0.0001)
    #         self.projypanels_arescaled = True
    #         self.projy_pad_scales = projy_pad_scales

    #         projx_pad_scales = []
    #         for plothist1d in self.panelprojx_plothist1d_list:
    #             tmp_pad_max = plothist1d.GetPadMax()
    #             tmp_pad_scale = 1.0
    #             if tmp_pad_max > 0:
    #                 tmp_pad_scale = eval(
    #                     "{:.{p}g}".format(self.projx_global_max / tmp_pad_max, p=3)
    #                 )  # This shortens it to 3 sigfigs?
    #             # This will scale by that and make a multiplier string
    #             # plothist1d.Scale(value=tmp_pad_scale, multipstring=True)
    #             plothist1d.Scale(value=tmp_pad_scale, opts=["mutlipstring"])
    #             projx_pad_scales.append(tmp_pad_scale)
    #             plothist1d.SetMaximum(value=self.projx_global_max, headroom_scale=1.2)
    #             plothist1d.SetMinimum(value=self.projx_global_max * 0.0001)
    #         self.projxpanels_arescaled = True
    #         self.projx_pad_scales = projx_pad_scales
    #         self.panelsarescaled = True
    #     if "undomaxpad" in opts and self.panelsarescaled:
    #         for i in range(len(self.panelprojy_plothist1d_list)):
    #             tmp_plothist1d = self.panelprojy_plothist1d_list[i].Scale(
    #                 value=1.0 / projy_pad_scales[i]
    #             )
    #         for i in range(len(self.panelprojx_plothist1d_list)):
    #             tmp_plothist1d = self.panelprojx_plothist1d_list[i].Scale(
    #                 value=1.0 / projx_pad_scales[i]
    #             )
    #         self.panelsarescaled = False

    def GetPanelScales(self, proj="x", is_ratio=False):
        """
        Gives you the scales for the pads if you need them. Will return a list of 1's otherwise
        """
        if proj == "x":
            n_panels = self.n_ybins
        else:  # proj == "y"
            n_panels = self.n_xbins
        dummy_scales = [1.0] * n_panels
        if "projpanel_scales_dict" not in self:
            return dummy_scales
        elif proj not in self.projpanel_scales_dict:
            return dummy_scales

        return self.projpanel_scales_dict[proj]
        # if proj == "x":
        #     return self.projx_pad_scales
        # else:  # proj == "y"
        #     return self.projy_pad_scales

    def RescalePanelPadsRatios(self, axis="", opts=[]):
        if not self.do_ratio:
            return
        ratio_global_max = 1.49999
        ratio_global_min = 0.49999
        for plothist1d in self.panelproj_plothist1d_axisdict[axis]:
            if not plothist1d.ratios_set:
                plothist1d.SetRatioHists()
            tmp_ratio_max = plothist1d.ratio_max
            ratio_global_max = max(tmp_ratio_max, ratio_global_max)
            tmp_ratio_min = plothist1d.ratio_min
            ratio_global_min = min(tmp_ratio_min, ratio_global_min)
        if "panelproj_ratio_globalmax_dict" not in self:
            self.panelproj_ratio_globalmax_dict = {}
        self.panelproj_ratio_globalmax_dict[axis] = ratio_global_max
        if "panelproj_ratio_globalmin_dict" not in self:
            self.panelproj_ratio_globalmin_dict = {}
        self.panelproj_ratio_globalmin_dict[axis] = ratio_global_min

        for plothist1d in self.panelproj_plothist1d_axisdict[axis]:
            plothist1d.SetRatioYRange(
                i_ratio_max=ratio_global_max,
                i_ratio_min=ratio_global_min,
                headroom_scale=1.1,
            )

    def RescalePanelPadsRatios_old(self, opts=[]):
        if not self.do_ratio:
            return
        projy_ratio_global_max = 1.49999
        projy_ratio_global_min = 0.49999
        for plothist1d in self.panelprojy_plothist1d_list:
            if not plothist1d.ratios_set:
                plothist1d.SetRatioHists()
            tmp_ratio_max = plothist1d.ratio_max
            projy_ratio_global_max = max(tmp_ratio_max, projy_ratio_global_max)
            tmp_ratio_min = plothist1d.ratio_min
            projy_ratio_global_min = min(tmp_ratio_min, projy_ratio_global_min)
        self.projy_ratio_global_max = projy_ratio_global_max
        self.projy_ratio_global_min = projy_ratio_global_min

        for plothist1d in self.panelprojy_plothist1d_list:
            plothist1d.SetRatioYRange(
                i_ratio_max=self.projy_ratio_global_max,
                i_ratio_min=self.projy_ratio_global_min,
                headroom_scale=1.1,
            )

        projx_ratio_global_max = 1.49999
        projx_ratio_global_min = 0.49999
        for plothist1d in self.panelprojx_plothist1d_list:
            if not plothist1d.ratios_set:
                plothist1d.SetRatioHists()
            tmp_ratio_max = plothist1d.ratio_max
            projx_ratio_global_max = max(tmp_ratio_max, projx_ratio_global_max)
            tmp_ratio_min = plothist1d.ratio_min
            projx_ratio_global_min = min(tmp_ratio_min, projx_ratio_global_min)
        self.projx_ratio_global_max = projx_ratio_global_max
        self.projx_ratio_global_min = projx_ratio_global_min

        for plothist1d in self.panelprojx_plothist1d_list:
            plothist1d.SetRatioYRange(
                i_ratio_max=self.projx_ratio_global_max,
                i_ratio_min=self.projx_ratio_global_min,
                headroom_scale=1.1,
            )

    def GetPanelGridValues(self, n_panels=3, grid_option="square", set_grid_x=0):
        """
        Finds the number of x and y panels for a panel plot, and the number of
        buffer panels left. It ensures there is at least one buffer panel

        Args:
            n_panels (int): the number of panels you need for your panel plot, 3 is really the minimum that makes sense
            grid_option (string): the style of grid. 'square' gets it as square as possible, good for talks and single
                column papers. 'tall' makes it 2 or 3 panels wide, good for double column papers. 'singlecolumn' makes it
                really long, with one hist in each row, good for something idk
            set_grid_x (int): manual override for the number of columns, will figure out the rest for you if set to > 0
        Returns:
            grid_x (int): number number of panels in horizontal
            grid_y (int): number of panels in vertical direction
            n_buffer_panels (int): number of empty panels that will be left
        """
        # This assigns member values grid_x grid_y and n_buffer_panels
        # You can use these to figure out how to build your panel canvas
        grid_x = 1
        grid_y = 1
        n_buffer_panels = 0
        if n_panels <= 3:
            print(
                "Plot2D: \tWarning: trying to do 3 or less panels for a panel plot. Defaulting to single column..."
            )
            grid_option = "singlecolumn"
            # sys.exit(1)
        # This option tries to get it as evenly as possible for x and y grid
        if grid_option == "square":
            # New way of doing it?
            tmp_grid_x = math.ceil(math.sqrt(n_panels))
            tmp_grid_y = tmp_grid_x
            n_buffer_panels = tmp_grid_x * tmp_grid_y - n_panels

            req_buffer = 2
            if tmp_grid_y > 3:
                req_buffer = 3
            if n_buffer_panels > tmp_grid_x:
                tmp_grid_y -= math.floor(n_buffer_panels / tmp_grid_x)
                n_buffer_panels = tmp_grid_x * tmp_grid_y - n_panels
            while n_buffer_panels % tmp_grid_x == 0:
                if tmp_grid_y == 1:
                    break
                tmp_grid_x += 1
                n_buffer_panels = tmp_grid_x * tmp_grid_y - n_panels
                if n_buffer_panels > tmp_grid_x:
                    tmp_grid_y -= math.floor(n_buffer_panels / tmp_grid_x)
                    n_buffer_panels = tmp_grid_x * tmp_grid_y - n_panels
            grid_x = tmp_grid_x
            grid_y = tmp_grid_y
        # This makes a longer version prioritizing a narrower plot (maybe better for 2 (text) column publication)
        elif grid_option == "tall":
            tmp_grid_x = 2
            tmp_grid_y = math.ceil(n_panels / tmp_grid_x)
            while tmp_grid_y > 6:
                if tmp_grid_x >= 4:
                    break
                tmp_grid_x += 1
                tmp_grid_y = math.ceil(n_panels / tmp_grid_x)
            grid_x = tmp_grid_x
            grid_y = tmp_grid_y
            n_buffer_panels = grid_x * grid_y - n_panels
        # This makes really wide hists in a single column
        elif grid_option == "singlecolumn":
            grid_x = 1
            grid_y = n_panels
            n_buffer_panels = 0
        # If you're manually setting the grid_x, just do that
        if set_grid_x > 0:
            grid_x = set_grid_x
            grid_y = math.ceil(n_panels / grid_x)
            n_buffer_panels = grid_x * grid_y - n_panels
        grid_x = grid_x
        grid_y = grid_y
        n_buffer_panels = n_buffer_panels
        return grid_x, grid_y, n_buffer_panels

    def SetGridCanvas(self, name="", grid_option="square", set_grid_x=0):
        """
        Make a grid canvas for the x and y panel projections. A single set are set for each instance of PlotHist2D, and can be reused

        Args:
            name (string): name for each canvas. it's good practice to use a unique name for each canvas you make globally
            grid_option (string): figures out how to arrange the panels, see GetPanelGridValues
            set_grid_x (int): manual override for how wide you set your grid, see GetPanelGridValues
        Returns:
            None, but sets various functions
        """

        self.projx_gridcanvas = self.GetGridCanvas(
            axis="x", name=name, grid_option=grid_option, set_grid_x=set_grid_x
        )
        self.projy_gridcanvas = self.GetGridCanvas(
            axis="y", name=name, grid_option=grid_option, set_grid_x=set_grid_x
        )
        # Get the pad widths and heights

    def GetGridCanvas(self, axis="x", name="", grid_option="square", set_grid_x=0):
        """
        Get the grid canvas for x or y panel projections

        Args:
            TODO

        Returns:
            A grid canvas
        """
        print("PlotHist2D.GridCanvas: \tMaking the grid canvases")
        if axis == "x":
            if "projx_gridcanvas" in self:
                return self.projx_gridcanvas
            n_proj_panels = self.n_ybins
            hor_title = self.x_title
        if axis == "y":
            if "projy_gridcanvas" in self:
                return self.projy_gridcanvas
            n_proj_panels = self.n_xbins
            hor_title = self.y_title

        grid_x, grid_y, n_buffer_panels = self.GetPanelGridValues(
            n_panels=n_proj_panels,
            grid_option=grid_option,
            set_grid_x=set_grid_x,
        )

        projcanvas_basename = ""
        if name != "":
            projcanvas_basename = name
        elif "canvas_basename" in self:
            projcanvas_basename = self.canvas_basename
        else:
            projcanvas_basename = self.MakeUniqueCanvasName()
        width = 3680
        height = 2700

        self.panel_rightmarg = 0.025
        self.panel_leftmarg = 0.09
        self.panel_topmarg = 0.05
        self.panel_bottommarg = 0.1
        self.plottitle_size = 0.068
        if "title" in self:
            height = round(1.04 * height)
            tmp_panel_topmarg = self.panel_topmarg
            tmp_panel_topmarg = (self.panel_topmarg + 0.04) / 1.04
            self.panel_topmarg = tmp_panel_topmarg
        proj_gridcanvas = GridCanvas(
            name="%s_proj%s_panel" % (projcanvas_basename, axis.capitalize()),
            nPadsX=grid_x,
            nPadsY=grid_y,
            ww=width,
            wh=height,
        )
        proj_gridcanvas.ResetPads()

        proj_gridcanvas.SetRightMargin(self.panel_rightmarg)
        proj_gridcanvas.SetLeftMargin(self.panel_leftmarg)
        proj_gridcanvas.SetTopMargin(self.panel_topmarg)
        proj_gridcanvas.SetBottomMargin(self.panel_bottommarg)

        self.axistitle_size = 0.05
        proj_gridcanvas.SetTitleSize(height * self.axistitle_size)
        proj_gridcanvas.SetXTitle(hor_title)
        proj_gridcanvas.SetYTitle(self.xy_vert_title)
        proj_gridcanvas.SetTitle(self.title)

        proj_gridcanvas.SetInterpadSpace(0.0)

        panel_width = (
            1 - proj_gridcanvas.GetRightMargin() - proj_gridcanvas.GetLeftMargin()
        ) / grid_x
        panel_height = (
            1 - proj_gridcanvas.GetTopMargin() - proj_gridcanvas.GetBottomMargin()
        ) / grid_y

        buffer_width = panel_width * n_buffer_panels
        buffer_height = panel_height

        buffer_x1 = proj_gridcanvas.GetLeftMargin() + (grid_x - n_buffer_panels) * panel_width
        buffer_x2 = 1 - proj_gridcanvas.GetRightMargin()
        buffer_y1 = proj_gridcanvas.GetBottomMargin()
        buffer_y2 = proj_gridcanvas.GetBottomMargin() + panel_height

        if axis == "x":
            self.projx_grid_x = grid_x
            self.projx_grid_y = grid_y
            self.projx_n_buffer_panels = n_buffer_panels
            self.projx_panel_width = panel_width
            self.projx_panel_height = panel_height
            self.projx_buffer_x1 = buffer_x1
            self.projx_buffer_x2 = buffer_x2
            self.projx_buffer_y1 = buffer_y1
            self.projx_buffer_y2 = buffer_y2

            # self.projx_gridcanvas = proj_gridcanvas
        if axis == "y":
            self.projy_grid_x = grid_x
            self.projy_grid_y = grid_y
            self.projy_n_buffer_panels = n_buffer_panels
            self.projy_panel_width = panel_width
            self.projy_panel_height = panel_height
            self.projy_panel_height = panel_height
            self.projy_buffer_x1 = buffer_x1
            self.projy_buffer_x2 = buffer_x2
            self.projy_buffer_y1 = buffer_y1
            self.projy_buffer_y2 = buffer_y2
        return proj_gridcanvas

    def GetTitleLatex(self, do_ratio=False):
        title_string = self.title
        if do_ratio:
            title_string += " Ratio"
        title_latex = ROOT.TLatex(
            self.panel_leftmarg + 0.5 * (1 - self.panel_leftmarg - self.panel_rightmarg),
            0.99,
            title_string,
        )
        title_latex.SetTextAlign(23)
        title_latex.SetTextFont(52)
        title_latex.SetTextSize(self.plottitle_size)
        return title_latex

    def DrawHistsOnGridCanvas(self, axis="x"):
        canvas = self.GetGridCanvas(axis=axis)
        if axis == "x":
            # panelproj_plothist1d_list = self.panelprojx_plothist1d_list
            n_panelbins = self.n_ybins
            panel_width = self.projx_panel_width
            panel_height = self.projx_panel_height
            leg_x1 = self.projx_buffer_x1 + 0.01
            leg_y1 = self.projx_buffer_y1 + 0.01
            leg_x2 = leg_x1 + panel_width - 0.02
            leg_y2 = leg_y1 + panel_height - 0.02
        else:
            # panelproj_plothist1d_list = self.panelprojy_plothist1d_list
            n_panelbins = self.n_xbins
            panel_width = self.projy_panel_width
            panel_height = self.projy_panel_height
            leg_x1 = self.projy_buffer_x1 + 0.01
            leg_y1 = self.projy_buffer_y1 + 0.01
            leg_x2 = leg_x1 + panel_width - 0.02
            leg_y2 = leg_y1 + panel_height - 0.02

        canvas.SetYTitle(self.xy_vert_title)
        binrange_textsize = 0.025
        canvas.ResetPads()
        canvas.cd()
        canvas.Draw()
        for i in range(1, n_panelbins + 1):
            pad = canvas.cd(i)
            pad.SetFrameLineWidth(2)
            pad.Draw()
            pad = self.panelproj_plothist1d_axisdict[axis][i - 1].DrawDummyHistOnPad(pad)
            pad.Modified()
            # This makes sure all the bin ranges are the right size
            if "binrange_latex" in self.panelproj_plothist1d_axisdict[axis][i - 1]:
                if not self.panelproj_plothist1d_axisdict[axis][i - 1].binrange_is_drawn:
                    tmp_latex = self.panelproj_plothist1d_axisdict[axis][i - 1].binrange_latex
                    tmp_str_size = tmp_latex.GetXsize() / panel_width
                    if tmp_str_size > 0.85:
                        tmp_text_size = self.panelproj_plothist1d_axisdict[axis][
                            i - 1
                        ].binrange_latex.GetTextSize()
                        binrange_textsize = min(
                            tmp_text_size * 0.85 / tmp_str_size,
                            binrange_textsize,
                        )
        for i in range(1, n_panelbins + 1):
            pad = canvas.cd(i)
            # pad.SetFrameLineWidth(2)
            pad.Draw()
            if "binrange_latex" in self.panelproj_plothist1d_axisdict[axis][i - 1]:
                if not self.panelproj_plothist1d_axisdict[axis][i - 1].binrange_is_drawn:
                    # panelproj_plothist1d_list[i-1].binrange_latex.SetTextSize(binrange_textsize)
                    self.panelproj_plothist1d_axisdict[axis][i - 1].SetStringsOnPad(
                        range_textsize=binrange_textsize
                    )
            pad = self.panelproj_plothist1d_axisdict[axis][i - 1].DrawHistsOnPad(
                i_pad=pad, opts=["dobinrange", "doscale"]
            )
            pad.RedrawAxis()
            pad.Modified()
            # pad.Update()
        # Draw the legend
        # pad = canvas.cd(self.n_xbins + 1)

        canvas.cd()
        # pad.Draw()
        leg = TLegend(leg_x1, leg_y1, leg_x2, leg_y2)
        leg = self.panelproj_plothist1d_axisdict[axis][0].GetLegend(
            x1=leg_x1, y1=leg_y1, x2=leg_x2, y2=leg_y2, i_do_ratio=False
        )

        leg.Draw()

        title_latex = self.GetTitleLatex(do_ratio=False)
        title_latex.Draw()
        canvas.cd()
        canvas.SetHistTexts()
        canvas.Draw()

        if axis == "x":
            projvarname = self.x_shortname
        if axis == "y":
            projvarname = self.y_shortname

        outname = str("test%03d_proj%s.pdf" % (self.canvas_counter, projvarname))
        if "base_outname" in self:
            outname = str(
                "%s_%03d_proj%s.pdf" % (self.base_outname, self.canvas_counter, projvarname)
            )

        print(outname)
        canvas.Print(outname)
        canvas.ResetPads()
        # pad = canvas.cd(self.n_xbins + 1)
        # pad.Clear()
        canvas.Modified()
        canvas.Update()
        del canvas

    def DrawRatiosOnGridCanvas(self, axis="x"):
        canvas = self.GetGridCanvas(axis=axis)
        if axis == "x":
            # panelproj_plothist1d_list = self.panelprojx_plothist1d_list
            n_panelbins = self.n_ybins
            panel_width = self.projx_panel_width
            panel_height = self.projx_panel_height
            leg_x1 = self.projx_buffer_x1 + 0.01
            leg_y1 = self.projx_buffer_y1 + 0.01
            leg_x2 = leg_x1 + panel_width - 0.02
            leg_y2 = leg_y1 + panel_height - 0.02
        else:
            # panelproj_plothist1d_list = self.panelprojy_plothist1d_list
            n_panelbins = self.n_xbins
            panel_width = self.projy_panel_width
            panel_height = self.projy_panel_height
            leg_x1 = self.projy_buffer_x1 + 0.01
            leg_y1 = self.projy_buffer_y1 + 0.01
            leg_x2 = leg_x1 + panel_width - 0.02
            leg_y2 = leg_y1 + panel_height - 0.02

        if not self.panelproj_plothist1d_axisdict[axis][0].ratios_set:
            print(
                "PlotHist2D.DrawHistsOnGridCanvas: \tWARNING asked to draw ratios and ratios not set. Will try setting them internally"
            )
        canvas.SetYTitle(
            self.panelproj_plothist1d_axisdict[axis][0].ref_ratio_line.GetYaxis().GetTitle()
        )
        binrange_textsize = 0.025
        canvas.ResetPads()
        canvas.cd()
        canvas.Draw()
        for i in range(1, n_panelbins + 1):
            pad = canvas.cd(i)
            pad.SetFrameLineWidth(2)
            pad.Draw()
            pad = self.panelproj_plothist1d_axisdict[axis][i - 1].DrawDummyRatioOnPad(pad)
            pad.Modified()
            # This makes sure all the bin ranges are the right size
            if "binrange_latex" in self.panelproj_plothist1d_axisdict[axis][i - 1]:
                if not self.panelproj_plothist1d_axisdict[axis][i - 1].binrange_is_drawn:
                    tmp_latex = self.panelproj_plothist1d_axisdict[axis][i - 1].binrange_latex
                    tmp_str_size = tmp_latex.GetXsize() / panel_width
                    if tmp_str_size > 0.85:
                        tmp_text_size = self.panelproj_plothist1d_axisdict[axis][
                            i - 1
                        ].binrange_latex.GetTextSize()
                        binrange_textsize = min(
                            tmp_text_size * 0.85 / tmp_str_size,
                            binrange_textsize,
                        )
        for i in range(1, n_panelbins + 1):
            pad = canvas.cd(i)
            # pad.SetFrameLineWidth(2)
            pad.Draw()
            if "binrange_latex" in self.panelproj_plothist1d_axisdict[axis][i - 1]:
                if not self.panelproj_plothist1d_axisdict[axis][i - 1].binrange_is_drawn:
                    # panelproj_plothist1d_list[i-1].binrange_latex.SetTextSize(binrange_textsize)
                    self.panelproj_plothist1d_axisdict[axis][i - 1].SetStringsOnPad(
                        range_textsize=binrange_textsize
                    )
            pad = self.panelproj_plothist1d_axisdict[axis][i - 1].DrawRatiosOnPad(
                i_pad=pad, opts=["dobinrange"]
            )
            pad.Modified()
            # pad.Update()
        # Draw the legend
        # pad = canvas.cd(self.n_xbins + 1)

        canvas.cd()
        # pad.Draw()
        leg = TLegend(leg_x1, leg_y1, leg_x2, leg_y2)
        leg = self.panelproj_plothist1d_axisdict[axis][0].GetLegend(
            x1=leg_x1, y1=leg_y1, x2=leg_x2, y2=leg_y2, i_do_ratio=True
        )
        leg.Draw()

        title_latex = self.GetTitleLatex(do_ratio=True)
        title_latex.Draw()
        canvas.cd()
        canvas.SetHistTexts()
        canvas.Draw()

        if axis == "x":
            projvarname = self.x_shortname
        if axis == "y":
            projvarname = self.y_shortname

        outname = str("ratio_test%03d_proj%s.pdf" % (self.canvas_counter, projvarname))
        if "base_outname" in self:
            outname = str(
                "%s_ratio_%03d_proj%s.pdf" % (self.base_outname, self.canvas_counter, projvarname)
            )

        print(outname)
        canvas.Print(outname)
        canvas.ResetPads()
        # pad = canvas.cd(self.n_xbins + 1)
        # pad.Clear()
        canvas.Modified()
        canvas.Update()
        del canvas

    def SetPanelProjPlotHist1DList(self, axis=""):
        """
        Set the lists of PlotHist1D objects for the panel plots

        Returns:
            None (sets two lists of PlotHist1D objects)
        """
        if "panelprojx_inputdict_list" not in self or "panelprojy_inputdict_list" not in self:
            print(
                "PlotHist2D.SetPlotHist1DPanelList: \tWARNING could not find projection hist lists, trying to them now..."
            )
            self.SetPanelProjHists()

        # Loop over the lists for each projection
        if axis != "":
            projlist = [axis]
        for proj in projlist:
            tmp_projdict_list = []
            hor_axis_title = self.x_title
            vert_axis_title = self.xy_vert_title
            rangestring_list = self.x_rangestring_list
            tmp_varinfo_dict = {"x": self.varinfo_dict["x"]}

            if proj == "x":
                tmp_projdict_list = self.panelprojx_inputdict_list
            else:  # if proj == "y":
                tmp_varinfo_dict = {"x": self.varinfo_dict["y"]}
                tmp_projdict_list = self.panelprojy_inputdict_list
                hor_axis_title = self.y_title
                rangestring_list = self.y_rangestring_list

            if len(rangestring_list) != len(tmp_projdict_list):
                print(
                    "PlotHist2D.SetPlotHist1DPanelList: \tERROR hists are not matched to range string lists. exiting..."
                )
                sys.exit(1)
            proj_global_max = 0.0
            tmp_plothist1d_list = []
            for i in range(len(tmp_projdict_list)):
                tmp_plothist1d = PlotHist1D(
                    i_hist_dict=tmp_projdict_list[i],
                    title="",
                    i_varinfo_dict=tmp_varinfo_dict,
                    opts=self.opts_panelproj,
                )
                # TODO: maybe range string gets handled internally with drawing pads?
                tmp_plothist1d.SetStringsOnPad(i_range_str=rangestring_list[i])
                tmp_plothist1d_list.append(tmp_plothist1d)
                tmp_pad_max = tmp_plothist1d.GetPadMax()
                proj_global_max = max(proj_global_max, tmp_pad_max)

            if "panelproj_plothist1d_axisdict" not in self:
                self.panelproj_plothist1d_axisdict = {}
            self.panelproj_plothist1d_axisdict[proj] = tmp_plothist1d_list
            if "panelproj_globalmax_dict" not in self:
                self.panelproj_globalmax_dict = {}
            self.panelproj_globalmax_dict[proj] = proj_global_max
            if proj == "x":
                self.panelprojx_plothist1d_list = tmp_plothist1d_list
                self.projx_global_max = proj_global_max
            else:  # if proj == "y"
                self.panelprojy_plothist1d_list = tmp_plothist1d_list
                self.projy_global_max = proj_global_max

    def SetTotalProjPlotHist1Ds(self):
        """
        Set the PlotHist1D objects for the total projection plots

        Returns:
            None (sets two PlotHist1D objects)
        """
        if "totalprojx_inputdict" not in self or "totalprojy_inputdict" not in self:
            print(
                "PlotHist2D.SetPlotHist1DPanelList: \tWARNING could not find total projection hists, trying to them now..."
            )
            self.SetTotalProjHists()

        # Loop over the lists for each projection
        for proj in ["x", "y"]:
            tmp_projdict = {}
            hor_axis_title = self.x_title
            vert_axis_title = self.x_vert_title
            logx = self.x_logx
            logy = self.x_logy
            tmp_varinfo_dict = {"x": self.varinfo_dict["x"]}

            if proj == "x":
                tmp_projdict = self.totalprojx_inputdict
            else:  # if proj == "y":
                tmp_projdict = self.totalprojy_inputdict
                hor_axis_title = self.y_title
                vert_axis_title = self.y_vert_title
                logx = self.y_logx
                logy = self.y_logy
                tmp_varinfo_dict = {"y": self.varinfo_dict["y"]}

            tmp_plothist1d = PlotHist1D(
                i_hist_dict=tmp_projdict,
                title="",
                i_varinfo_dict=tmp_varinfo_dict,
                opts=self.opts_totalproj,
            )
            if proj == "x":
                self.totalprojx_plothist1d = tmp_plothist1d
            else:  # if proj == "y":
                self.totalprojy_plothist1d = tmp_plothist1d

    # TODO something about arranging panel texts based on where bin contents are?
    # TODO bin width normalizations for panels (check xsecplots on how to do that)


def main():
    ROOT.TH1.AddDirectory(ROOT.kFALSE)

    factory = PlotFactory("/Users/nova/git/CCQENu/plotting/config/plotdriver_plotconfig.json")
    factory.MakeAllPlotHists()
    colors = {
        "kP8Blue": ROOT.kP8Blue,
        "kP8Orange": ROOT.kP8Orange,
        "kP8Pink": ROOT.kP8Pink,
        "kP8Red": ROOT.kP8Red,
        "kP10Blue": ROOT.kP10Blue,
        "kP10Yellow": ROOT.kP10Yellow,
        "kP10Orange": ROOT.kP10Orange,
        "kP10Violet": ROOT.kP10Violet,
        "kP10Ash": ROOT.kP10Ash,
    }
    for key in colors:
        print('"%s": %s,' % (key, str(colors[key])))


if __name__ == "__main__":
    main()
