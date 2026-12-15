#include "fits/DoTheFit.h"

#include "Minuit2/Minuit2Minimizer.h"
#include "MnvH2D.h"
#include "TMinuitMinimizer.h"
#include "fits/MultiScaleFactors.h"
#include "utils/SyncBands.h"

//#define DEBUG

namespace fit {

int DoTheFit(std::map<const std::string, std::vector<PlotUtils::MnvH1D*>> fitHists,
             const std::map<const std::string, std::vector<PlotUtils::MnvH1D*>> unfitHists,
             const std::map<const std::string, PlotUtils::MnvH1D*> dataHist,
             const std::map<const std::string, bool> includeInFit,
             const std::vector<std::string> categories,
             const fit_type type,
             const int lowBin, const int hiBin,
             const bool binbybin,
             const std::string outputDir) {
    // takes the histograms in unfitHists[sample][category], fits to dataHist by combining all the samples by changing the normalization of the category templates and then makes fitHists[sample][category] which contains the best template fit for each universe.
    // writes the chi2 value, parameters and covariance of the parameters into the output root file but does not return them.

    // make a fitter
    auto* mini2 = new ROOT::Minuit2::Minuit2Minimizer(ROOT::Minuit2::kCombined);

    int ncat = categories.size();

    // the fit code wants TH1D so make a copy of the data for that purpose
    std::map<const std::string, TH1D*> dataHistCV;
    TString aname;
    int count = 0;
    for (auto sample : dataHist) {
        if (count == 0) {
            aname = dataHist.at(sample.first)->GetName();
            count++;
        }
        std::cout << "samples in aname loop: " << sample.first << std::endl;
        dataHistCV[sample.first] = (TH1D*)dataHist.at(sample.first)->Clone();
    }

    // Split isn't set up here :/
    // std::vector<std::string> parsekey = split(aname, "___");
    // std::string var = parsekey[3];

    // long winded way to pull out the universes list
    // could make this in to a consistency check later.
    // this assumes that all histograms have the same universes, which they really should

    std::vector<std::string> universes;
    PlotUtils::MnvH1D* ahist;
    int acount = 0;

    for (auto sample : unfitHists) {
        std::cout << "samples in unfitHists loop: " << sample.first << std::endl;
        acount++;
        if (acount > 1) continue;
        ahist = sample.second.at(0);
        universes = ahist->GetVertErrorBandNames();
        //universes.push_back("CV");
        universes.insert(universes.begin(),"CV");
        std::cout << " universe names:" ;
        for (auto a:universes){
            std::cout << a << ", ";
        }
        std::cout << std::endl;
    }

    // make objects to contain the fit information
    // PlotUtils::MnvH1D parameters(TString("parameters_" + aname), "fit parameters", ncat, 0.0, double(ncat));
    // PlotUtils::MnvH2D covariance(TString("covariance_" + aname), "fit parameters", ncat, 0.0, double(ncat), ncat, 0.0, double(ncat));
    // PlotUtils::MnvH1D fcn(TString("fcn_" + aname), "fcn", 1, 0., 1.);
    // Change names since it doesn't really make since to do that like before -NHV
    // PlotUtils::MnvH1D parameters(TString("h___QElike___fit_parameters___var___reconstructed"), "fit parameters", ncat, 0.0, double(ncat));
    // PlotUtils::MnvH2D covariance(TString("h___QElike___fit_covariance___var___reconstructed"), "fit parameters", ncat, 0.0, double(ncat), ncat, 0.0, double(ncat));
    // PlotUtils::MnvH1D fcn(TString("h___QElike___fit_fcn___var___reconstructed"), "fcn", 1, 0., 1.);
    
    // make objects to contain the fit information
    PlotUtils::MnvH1D parameters(TString("parameters_" + aname), "fit parameters", ncat, 0.0, double(ncat));
    PlotUtils::MnvH2D covariance(TString("covariance_" + aname), "covariance", ncat, 0.0, double(ncat), ncat, 0.0, double(ncat));
    // PlotUtils::MnvH2D correlation(TString("correlation_" + aname), "correlation", ncat, 0.0, double(ncat), ncat, 0.0, double(ncat));
    PlotUtils::MnvH1D fcn(TString("fcn" + aname), "fcn", 1, 0., 1.);
    std::cout << "covariance" << covariance.GetName() << std::endl;

    TMatrixD variants(ncat, ncat);
    TVectorD theparameters(ncat);
    TMatrixDSym CovMatrix(ncat, ncat);
    CovMatrix.ResizeTo(ncat, ncat);
    // add in the CV so you do a loop over universes

    universes.push_back("CV");

    //  now loop over all universes and fit each one
    for (auto univ : universes) {
        int nuniv;
        if (univ != "CV") {
            nuniv = ahist->GetVertErrorBand(univ)->GetNHists();
            fcn.AddVertErrorBandAndFillWithCV(univ, nuniv);
            parameters.AddVertErrorBandAndFillWithCV(univ, nuniv);
            covariance.AddVertErrorBandAndFillWithCV(univ, nuniv);
            // correlation.AddVertErrorBandAndFillWithCV(univ, nuniv);
            mini2->SetPrintLevel(0);

        } else {
            nuniv = 1;
            mini2->SetPrintLevel(1);
        }
        #ifdef DEBUG
        if (univ != "CV")continue;
        #endif
        

        // loop over universes within a band
        for (int iuniv = 0; iuniv < nuniv; iuniv++) {
           
            std::cout << " now do the fit for " << univ << " " << iuniv << std::endl;
            // make a local TH1F map unfitHistsCV that the fitter expects
            std::map<const std::string, std::vector<TH1D*>> unfitHistsCV;
            // std::vector<double> unfitHistsFrac = {0,0,0,0};
            // double mctot_int = 0.0;

            if (univ == "CV") {
                for (auto sample : unfitHists) {
                    for (int i = 0; i < ncat; i++) {
                        TString name = unfitHists.at(sample.first).at(i)->GetName() + TString("_" + univ);
                        TH1D* hist = (TH1D*)unfitHists.at(sample.first).at(i)->Clone(name);
                        unfitHistsCV[sample.first].push_back(hist);
                        // unfitHistsFrac[i] += hist->Integral(1, hist->GetNbinsX());
                        // mctot_int += hist->Integral(1, hist->GetNbinsX());
                    }
                }
            } else {
                for (auto sample : unfitHists) {
                    for (int i = 0; i < ncat; i++) {
                        PlotUtils::MnvVertErrorBand* errorband = unfitHists.at(sample.first).at(i)->GetVertErrorBand(univ);
                        if (errorband == 0) {
                            std::cout << " no such band " << std::endl;
                        }
                        TString name = errorband->GetName();
                        name += TString("_" + univ);
                        TH1D* hist = (TH1D*)errorband->GetHist(iuniv)->Clone(name);
                        unfitHistsCV[sample.first].push_back(hist);
                    }
                }
            }
            std::cout << " have made the local samples for this universe" << std::endl;

            // for (int thebin = lowBin; thebin <= hiBin; thebin++) {
            fit::MultiScaleFactors func2(unfitHistsCV, dataHistCV, includeInFit, type, lowBin, hiBin);

                // set parameters with lower limit of 0
                int nextPar = 0;
                int ndim = func2.NDim();
                for (unsigned int i = 0; i < func2.NDim(); ++i) {
                    std::string name = categories[i];
                    std::cout << " set parameter " << i << " " << name << std::endl;
                    // mini2->SetVariable(i, name, 1.0, 0.1);
                    mini2->SetLowerLimitedVariable(i, name, 1.0, 0.1, 0.0);
                    // mini2->SetUpperLimitedVariable(i, name, 1.0, 0.1, upperLimit);
                    nextPar++;
                }

            if (nextPar != func2.NDim()) {
                std::cout << "The number of parameters was unexpected for some reason for fitHists1." << std::endl;
                return 6;
            }

            std::cout << "Have set up the parameters " << std::endl;

            // tell it what the fit function is
            mini2->SetFunction(func2);

            // do the actual fit
            bool success = true;
            mini2->Minimize();

                // https://root-forum.cern.ch/t/is-fit-validity-or-minimizer-status-more-important/30637
                int status = mini2->Status();
                std::cout << " fit status was " << status << std::endl;
                const double* dResults = mini2->X();
                // make it a vector.
                
                std::cout << "parameters: ";
                for (int i = 0; i < ndim; i++) {
                   
                    std::cout << i << " " << dResults[i] << " ";
                }
                std::cout << std::endl;
                if (status > 1) {
                    std::cout << "Printing Results." << std::endl;
                    mini2->PrintResults();
                    std::cout << "FIT FAILED" << std::endl;
                    success = false;
                    // return 7;
                } else {
                    std::cout << "Printing Results." << std::endl;
                    mini2->PrintResults();
                    std::cout << "FIT SUCCEEDED" << std::endl;
                    success = true;
                }

            // have done the fit, now rescale all histograms by the appropriate scale factors

                const double* combScaleResults = mini2->X();
                // make it a vector.
                std::vector<double> ScaleResults;

                ndim = func2.NDim();
                //TMatrixDSym CovMatrix(ncat, ncat);
                //CovMatrix.ResizeTo(ncat,ncat);
                
                //std::cout << "ncat" << ncat << std::endl;
                //CovMatrix.Print();
                for (int i = 0; i < ndim; i++) {
                    ScaleResults.push_back(combScaleResults[i]);

                    if (true){
                        for (int j = 0; j < ndim; j++){
                            //std::cout << i << " " << j << std::endl;
                            CovMatrix[i][j] = mini2->CovMatrix(i, j);
                        }
                    }
                }
                CovMatrix.Print();


            if (!success) {
                // if it failed, just scale the components to the data with the original ratios
                for (auto sample : fitHists) {
                    double tot = 0;
                    double data = dataHist.at(sample.first)->Integral(lowBin, hiBin);
                    for (int i = 0; i < func2.NDim(); i++) {
                        if (univ == "CV") {
                            tot += fitHists[sample.first][i]->Integral(lowBin, hiBin);
                        } else {
                            PlotUtils::MnvVertErrorBand* errorband = fitHists.at(sample.first).at(i)->GetVertErrorBand(univ);
                            tot += errorband->GetHist(iuniv)->Integral(lowBin, hiBin);
                        }
                        ScaleResults[i] = data / tot;
                    }
                }
            }
            // print out the parameters
            std::cout << "fix <success> <status> <univ> <iuniv> <status> < <funcdim> <combScaleResults> <ScaleResults> >" << std::endl;
            std::cout << "fix " << success << " " << status << " " << univ << " " << iuniv << " " << status;
            for (int i = 0; i < func2.NDim(); i++) {
                std::cout << " " << i << " " << combScaleResults[i] << " " << ScaleResults[i];
            }
            std::cout << std::endl;

            // now record the parameters and rescale the template to return as fitHists
            if (univ == "CV") {
                fcn.SetBinContent(1, mini2->MinValue());
                for (int i = 0; i < func2.NDim(); i++) {
                    parameters.SetBinContent(i + 1, combScaleResults[i]);
                    for (int j = 0; j < func2.NDim(); j++) {
                        covariance.SetBinContent(i + 1, j + 1, mini2->CovMatrix(i, j));
                    }
                }
                // hack the main histogram by brute force
                for (auto sample : fitHists) {
                    for (int i = 0; i < func2.NDim(); i++) {
                        int nbins = fitHists[sample.first][i]->GetNbinsX();
                        for (int j = lowBin; j <= hiBin; j++) {
                            fitHists[sample.first][i]->SetBinContent(j, fitHists[sample.first][i]->GetBinContent(j) * combScaleResults[i]);
                            fitHists[sample.first][i]->SetBinError(j, fitHists[sample.first][i]->GetBinError(j) * ScaleResults[i]);
                        }
                    }
                }
            } else {
                // scale the error bands appropriately and record the changes in fcn, parameter, covariance
                TH1D* fcnhist = fcn.GetVertErrorBand(univ)->GetHist(iuniv);
                fcnhist->SetBinContent(1, mini2->MinValue());
                TH1D* phist = parameters.GetVertErrorBand(univ)->GetHist(iuniv);
                TH2D* chist = covariance.GetVertErrorBand(univ)->GetHist(iuniv);
                for (int i = 0; i < ncat; i++) {
                    phist->SetBinContent(i + 1, combScaleResults[i]);
                    for (int j = 0; j < ncat; j++) {
                        chist->SetBinContent(i + 1, j + 1, mini2->CovMatrix(i, j));
                    }
                }
                for (auto sample : fitHists) {
                    // need to figure out how to fill the fcn/parameter/covariance error bands.
                    for (int i = 0; i < ncat; i++) {
                        PlotUtils::MnvVertErrorBand* errorband = fitHists.at(sample.first).at(i)->GetVertErrorBand(univ);
                        TH1D* hist = errorband->GetHist(iuniv);
                        for (int j = lowBin; j <= hiBin; j++) {
                            // HMS change to only do the bin range
                            hist->SetBinContent(j, hist->GetBinContent(j) * combScaleResults[i]);
                            hist->SetBinError(j, hist->GetBinError(j) * ScaleResults[i]);
                        }
                    }
                    // hist->Scale(ScaleResults[i]);
                }
            }
            // }
        }  // end of nuniv loop
    }      // end of universes loop

    for (auto sample : fitHists) {
        for (int i = 0; i < ncat; i++) {
            SyncBands(fitHists[sample.first][i]);
        }
    }

    SyncBands(&fcn);
    SyncBands(&parameters);
    SyncBands(&covariance);

    fcn.MnvH1DToCSV("fcn", (outputDir + "/csv/").c_str());
    fcn.Write();
    parameters.MnvH1DToCSV("parameters", (outputDir + "/csv/").c_str());
    covariance.MnvH2DToCSV("parameters", (outputDir + "/csv/").c_str());
    parameters.Write();
    covariance.Write();
    return 0;
}

int DoTheFit(std::map<const std::string, std::vector<PlotUtils::MnvH1D*>> fitHists,
             PlotUtils::MnvH1D* parameters,
             const std::map<const std::string, std::vector<PlotUtils::MnvH1D*>> unfitHists,
             const std::map<const std::string, PlotUtils::MnvH1D*> dataHist,
             const std::map<const std::string, bool> includeInFit,
             const std::vector<std::string> categories,
             const fit_type type,
             const int lowBin, const int hiBin,
             const bool binbybin,
             const std::string outputDir,
             const int fitbin,
             const std::vector<std::string> fixed_categories) {
    // takes the histograms in unfitHists[sample][category], fits to dataHist by combining all the samples by changing the normalization of the category templates and then makes fitHists[sample][category] which contains the best template fit for each universe.
    // writes the chi2 value, parameters and covariance of the parameters into the output root file but does not return them.

    std::map<std::string, int> rebinMap{
        {"QElike", 1}, {"TrackSideband", 4}, {"BlobSideband", 4}, {"MultipBlobSideband", 4}};

    for (auto sample : dataHist) {
        dataHist.at(sample.first)->Rebin(rebinMap.at(sample.first));
        for (auto hist : unfitHists.at(sample.first)) {
            hist->Rebin(rebinMap.at(sample.first));
        }
    }
    // TODO: jank hard coding things
    std::map<const std::string, int> lowBinMap{
        {"QElike", 1}, {"TrackSideband", dataHist.at("TrackSideband")->FindFixBin(0.15)}, {"BlobSideband", dataHist.at("BlobSideband")->FindFixBin(0.15)}, {"MultipBlobSideband", 6}};
    std::map<const std::string, int> hiBinMap{
        {"QElike", dataHist.at("QElike")->GetNbinsX()}, {"TrackSideband", dataHist.at("TrackSideband")->FindFixBin(0.65)}, {"BlobSideband", dataHist.at("TrackSideband")->FindFixBin(0.65)}, {"MultipBlobSideband", hiBin}};

    for (auto sample : dataHist) {
        if (sample.first == "MultipBlobSideband") {
            lowBinMap["MultipBlobSideband"] = dataHist.at("MultipBlobSideband")->FindFixBin(0.35);
            hiBinMap["MultipBlobSideband"] = dataHist.at("MultipBlobSideband")->FindFixBin(0.85);
        }
    }

    // for (auto sample : dataHist) {
    //     std::string name = sample.first;
    //     int rebin = rebinMap.at(name);
    //     int lowbin = lowBinMap.at(name);
    //     int hibin = hiBinMap.at(name);

    //     int keepbins = hibin - lowbin + 1;
    //     if (keepbins % rebin != 0) {
    //         int smaller = 0;
    //         int bigger = 0;
    //         int addbins = rebin - keepbins % rebin;
    //         int subbins = keepbins % rebin;
    //         bool do_remove = false;
    //         if (addbins + keepbins > dataHist.at(name)->GetNbinsX()){
    //             do_remove = true;
    //         }
    //         if (addbins < subbins && !do_remove) {
    //             smaller = floor(double(addbins) / 2.0);
    //             bigger = ceil(double(addbins) / 2.0);
    //             if (lowbin - smaller < 1 || hibin + bigger > dataHist.at(name)->GetNbinsX()) do_remove = true;
    //         } else if (addbins > subbins || do_remove) {
    //             smaller = -floor(double(subbins) / 2.0);
    //             bigger = -ceil(double(subbins) / 2.0);
    //         } else {
    //             smaller = floor(double(addbins) / 2.0);
    //             bigger = ceil(double(addbins) / 2.0);
    //         }
    //         lowBinMap[name] -= smaller;
    //         hiBinMap[name] += bigger;
    //     }
    // }

    // make a fitter
    auto* mini2 = new ROOT::Minuit2::Minuit2Minimizer(ROOT::Minuit2::kCombined);

    int ncat = categories.size();

    // the fit code wants TH1D so make a copy of the data for that purpose
    std::map<const std::string, TH1D*> dataHistCV;
    TString aname;
    int count = 0;
    for (auto sample : dataHist) {
        if (count == 0) {
            aname = dataHist.at(sample.first)->GetName();
            count++;
        }
        std::cout << "samples in aname loop: " << sample.first << std::endl;
        dataHistCV[sample.first] = (TH1D*)dataHist.at(sample.first)->Clone();
    }

    // Split isn't set up here :/
    // std::vector<std::string> parsekey = split(aname, "___");
    // std::string var = parsekey[3];

    // long winded way to pull out the universes list
    // could make this in to a consistency check later.
    // this assumes that all histograms have the same universes, which they really should

    std::vector<std::string> universes;
    PlotUtils::MnvH1D* ahist;
    int acount = 0;

    for (auto sample : unfitHists) {
        std::cout << "samples in unfitHists loop: " << sample.first << std::endl;
        acount++;
        if (acount > 1) continue;
        ahist = sample.second.at(0);
        universes = ahist->GetVertErrorBandNames();
    }

    // make objects to contain the fit information
    // PlotUtils::MnvH1D parameters(TString("parameters_" + aname), "fit parameters", ncat, 0.0, double(ncat));
    std::string paramname = parameters->GetName();
    PlotUtils::MnvH2D covariance(TString("covariance_" + paramname), "fit parameters", ncat, 0.0, double(ncat), ncat, 0.0, double(ncat));
    PlotUtils::MnvH1D fcn(TString("fcn_" + paramname), "fcn", 1, 0., 1.);
    // Change names since it doesn't really make since to do that like before -NHV
    // PlotUtils::MnvH1D parameters(TString("h___QElike___fit_parameters___var___reconstructed"), "fit parameters", ncat, 0.0, double(ncat));
    // PlotUtils::MnvH2D covariance(TString("h___QElike___fit_covariance___var___reconstructed"), "fit parameters", ncat, 0.0, double(ncat), ncat, 0.0, double(ncat));
    // PlotUtils::MnvH1D fcn(TString("h___QElike___fit_fcn___var___reconstructed"), "fcn", 1, 0., 1.);

    // add in the CV so you do a loop over universes

    universes.push_back("CV");

    //  now loop over all universes and fit each one
    for (auto univ : universes) {
        int nuniv;
        if (univ != "CV") {
            nuniv = ahist->GetVertErrorBand(univ)->GetNHists();
            fcn.AddVertErrorBandAndFillWithCV(univ, nuniv);
            parameters->AddVertErrorBandAndFillWithCV(univ, nuniv);
            covariance.AddVertErrorBandAndFillWithCV(univ, nuniv);
        } else {
            nuniv = 1;
        }
        // loop over universes within a band
        for (int iuniv = 0; iuniv < nuniv; iuniv++) {
            std::cout << " now do the fit for " << univ << " " << iuniv << std::endl;
            // make a local TH1F map unfitHistsCV that the fitter expects
            std::map<const std::string, std::vector<TH1D*>> unfitHistsCV;
            std::vector<double> unfitHistsFrac = {0, 0, 0, 0};
            double mctot_int = 0.0;

            if (univ == "CV") {
                // std::cout << " after if CV " << std::endl;
                for (auto sample : unfitHists) {
                    for (int i = 0; i < ncat; i++) {
                        TString name = unfitHists.at(sample.first).at(i)->GetName() + TString("_" + univ);
                        TH1D* hist = (TH1D*)unfitHists.at(sample.first).at(i)->Clone(name);
                        unfitHistsCV[sample.first].push_back(hist);
                        unfitHistsFrac[i] += hist->Integral(1, hist->GetNbinsX());
                        mctot_int += hist->Integral(1, hist->GetNbinsX());
                    }
                }
            } else {
                std::cout << " after else from if CV " << std::endl;
                for (auto sample : unfitHists) {
                    std::cout << " looking at hist in sample " << sample.first << std::endl;

                    for (int i = 0; i < ncat; i++) {
                        // std::cout << " start of loop over cats " << i << std::endl;
                        PlotUtils::MnvVertErrorBand* errorband = unfitHists.at(sample.first).at(i)->GetVertErrorBand(univ);
                        if (errorband == 0) {
                            std::cout << " no such band " << std::endl;
                        }
                        // std::cout << " after making error band in cat " << i << std::endl;

                        TString name = errorband->GetName();
                        name += TString("_" + univ);
                        TH1D* hist = (TH1D*)errorband->GetHist(iuniv)->Clone(name);
                        // std::cout << " after clone band in cat " << i << std::endl;

                        unfitHistsCV[sample.first].push_back(hist);
                        // std::cout << " end of loop over cats " << i << std::endl;
                    }
                }
                // std::cout << " end of else " << std::endl;
            }
            std::cout << " have made the local samples for this universe" << std::endl;

            // for (int thebin = lowBin; thebin <= hiBin; thebin++) {
            // fit::MultiScaleFactors func2(unfitHistsCV, dataHistCV, includeInFit, type, lowBin, hiBin);
            fit::MultiScaleFactors func2(unfitHistsCV, dataHistCV, includeInFit, type, lowBinMap, hiBinMap);

            // set parameters with lower limit of 0
            int nextPar = 0;
            for (unsigned int i = 0; i < func2.NDim(); ++i) {
                double frac = unfitHistsFrac[i] / mctot_int;

                std::string name = categories[i];
                // if (name == "other" || name == "multipion") {
                if (std::find(fixed_categories.begin(), fixed_categories.end(), name) != fixed_categories.end()) {
                    std::cout << " fixing parameter " << i << " " << name << std::endl;
                    mini2->SetFixedVariable(i, name, 1.0);
                    // mini2->SetFixedVariable(i, name, frac);
                    nextPar++;
                    continue;
                }
                double lower_limit = 0.0;
                // double upper_limit = 2.0;
                // if (name=="qelike") {
                //     double lower_limit = 0.5;
                // }
                std::cout << " set lower limit "<< lower_limit << " for parameter " << i << " " << name << std::endl;
                // mini2->SetLowerLimitedVariable(i, name, 1.0, 0.1, lower_limit);
                // double frac = unfitHistsFrac[i]/mctot_int;

                // mini2->SetVariable(i, name, 1.0, 0.1);
                // mini2->SetVariableInitialRange(i, 0.0, 1.0/frac);
                // mini2->SetVariable(i, name, frac, 0.1);
                // mini2->SetVariableLimits(i, 0.0, 2.0);
                mini2->SetLowerLimitedVariable(i, name, 1.0, 0.1, 0.0);
                // mini2->SetLimitedVariable(i, name, 1.0, 0.01, 0.0, 1.0/frac);
                // std::cout << " set upper limit " << upper_limit << " for parameter " << i << " " << name << std::endl;

                nextPar++;
            }

            if (nextPar != func2.NDim()) {
                std::cout << "The number of parameters was unexpected for some reason for fitHists1." << std::endl;
                return 6;
            }

            std::cout << "Have set up the parameters " << std::endl;

            // tell it what the fit function is
            mini2->SetFunction(func2);

            // do the actual fit
            bool success = true;
            mini2->Minimize();

            // https://root-forum.cern.ch/t/is-fit-validity-or-minimizer-status-more-important/30637
            int status = mini2->Status();
            std::cout << " fit status was " << status << std::endl;
            if (status > 1) {
                std::cout << "Printing Results." << std::endl;
                mini2->PrintResults();
                std::cout << "FIT FAILED" << std::endl;
                success = false;
                assert(0);
            } else {
                std::cout << "Printing Results." << std::endl;
                mini2->PrintResults();
                std::cout << "FIT SUCCEEDED" << std::endl;
                success = true;
            }

            // have done the fit, now rescale all histograms by the appropriate scale factors

            const double* combScaleResults = mini2->X();
            // make it a vector.
            std::vector<double> ScaleResults;
            for (int i = 0; i < func2.NDim(); i++) {
                ScaleResults.push_back(combScaleResults[i]);
            }

            if (!success) {
                // if it failed, just scale the components to the data with the original ratios
                for (auto sample : fitHists) {
                    double tot = 0;
                    double data = dataHist.at(sample.first)->Integral(lowBin, hiBin);
                    for (int i = 0; i < func2.NDim(); i++) {
                        if (univ == "CV") {
                            tot += fitHists[sample.first][i]->Integral(lowBin, hiBin);
                        } else {
                            PlotUtils::MnvVertErrorBand* errorband = fitHists.at(sample.first).at(i)->GetVertErrorBand(univ);
                            tot += errorband->GetHist(iuniv)->Integral(lowBin, hiBin);
                        }
                        ScaleResults[i] = data / tot;
                    }
                }
            }
            // print out the parameters
            std::cout << "fix <success> <status> <univ> <iuniv> <status> < <funcdim> <combScaleResults> <ScaleResults> >" << std::endl;
            std::cout << "fix " << success << " " << status << " " << univ << " " << iuniv << " " << status;
            for (int i = 0; i < func2.NDim(); i++) {
                std::cout << " " << i << " " << combScaleResults[i] << " " << ScaleResults[i];
            }
            std::cout << std::endl;

            // now record the parameters and rescale the template to return as fitHists
            if (univ == "CV") {
                fcn.SetBinContent(1, mini2->MinValue());
                for (int i = 0; i < func2.NDim(); i++) {
                    parameters->SetBinContent(i + 1, combScaleResults[i]);
                    parameters->SetBinError(i + 1, mini2->CovMatrix(i, i));
                    for (int j = 0; j < func2.NDim(); j++) {
                        covariance.SetBinContent(i + 1, j + 1, mini2->CovMatrix(i, j));
                    }
                }
                // hack the main histogram by brute force
                for (auto sample : fitHists) {
                    for (int i = 0; i < func2.NDim(); i++) {
                        int nbins = fitHists[sample.first][i]->GetNbinsX();
                        for (int j = lowBin; j <= hiBin; j++) {
                            fitHists[sample.first][i]->SetBinContent(j, fitHists[sample.first][i]->GetBinContent(j) * combScaleResults[i]);
                            fitHists[sample.first][i]->SetBinError(j, fitHists[sample.first][i]->GetBinError(j) * ScaleResults[i]);
                        }
                    }
                }
            } else {
                // scale the error bands appropriately and record the changes in fcn, parameter, covariance
                TH1D* fcnhist = fcn.GetVertErrorBand(univ)->GetHist(iuniv);
                fcnhist->SetBinContent(1, mini2->MinValue());
                TH1D* phist = parameters->GetVertErrorBand(univ)->GetHist(iuniv);
                TH2D* chist = covariance.GetVertErrorBand(univ)->GetHist(iuniv);
                for (int i = 0; i < ncat; i++) {
                    phist->SetBinContent(i + 1, combScaleResults[i]);
                    for (int j = 0; j < ncat; j++) {
                        chist->SetBinContent(i + 1, j + 1, mini2->CovMatrix(i, j));
                    }
                }
                for (auto sample : fitHists) {
                    // need to figure out how to fill the fcn/parameter/covariance error bands.
                    for (int i = 0; i < ncat; i++) {
                        PlotUtils::MnvVertErrorBand* errorband = fitHists.at(sample.first).at(i)->GetVertErrorBand(univ);
                        TH1D* hist = errorband->GetHist(iuniv);
                        for (int j = lowBin; j <= hiBin; j++) {
                            // HMS change to only do the bin range
                            hist->SetBinContent(j, hist->GetBinContent(j) * combScaleResults[i]);
                            hist->SetBinError(j, hist->GetBinError(j) * ScaleResults[i]);
                        }
                    }
                    // hist->Scale(ScaleResults[i]);
                }
            }
            // }
        }  // end of nuniv loop
    }      // end of universes loop

    for (auto sample : fitHists) {
        for (int i = 0; i < ncat; i++) {
            SyncBands(fitHists[sample.first][i]);
        }
    }

    SyncBands(&fcn);
    SyncBands(parameters);
    SyncBands(&covariance);
    std::cout << "before write" << std::endl;
    fcn.MnvH1DToCSV("fcn", (outputDir + "/csv/").c_str());
    fcn.Write();
    parameters->MnvH1DToCSV("parameters", (outputDir + "/csv/").c_str());
    covariance.MnvH2DToCSV("parameters", (outputDir + "/csv/").c_str());
    // parameters->Write();
    covariance.Write();
    std::cout << "after write" << std::endl;

    return 0;
}
// //TODO: paramters etc need to have all errorbands set up
// int DoTheFit(std::map<const std::string, std::vector<PlotUtils::MnvH1D*>> fitHists,
//              std::vector<PlotUtils::MnvH1D*> parameters, PlotUtils::MnvH2D* covariance, PlotUtils::MnvH1D* fcn,
//              const std::map<const std::string, std::vector<PlotUtils::MnvH1D*>> unfitHists,
//              const std::map<const std::string, PlotUtils::MnvH1D*> dataHist,
//              const std::map<const std::string, bool> includeInFit,
//              const std::vector<std::string> categories,
//              const fit_type type,
//              const int lowBin, const int hiBin,
//              const bool binbybin,
//              const std::string outputDir,
//              const int fitbin) {
//     // takes the histograms in unfitHists[sample][category], fits to dataHist by combining all the samples by changing the normalization of the category templates and then makes fitHists[sample][category] which contains the best template fit for each universe.
//     // writes the chi2 value, parameters and covariance of the parameters into the output root file but does not return them.

//     // make a fitter
//     auto* mini2 = new ROOT::Minuit2::Minuit2Minimizer(ROOT::Minuit2::kCombined);

//     int ncat = categories.size();

//     // the fit code wants TH1D so make a copy of the data for that purpose
//     std::map<const std::string, TH1D*> dataHistCV;
//     TString aname;
//     int count = 0;
//     for (auto sample : dataHist) {
//         if (count == 0) {
//             aname = dataHist.at(sample.first)->GetName();
//             count++;
//         }
//         std::cout << "samples in aname loop: " << sample.first << std::endl;
//         dataHistCV[sample.first] = (TH1D*)dataHist.at(sample.first)->Clone();
//     }

//     // Split isn't set up here :/
//     // std::vector<std::string> parsekey = split(aname, "___");
//     // std::string var = parsekey[3];

//     // long winded way to pull out the universes list
//     // could make this in to a consistency check later.
//     // this assumes that all histograms have the same universes, which they really should

//     std::vector<std::string> universes;
//     PlotUtils::MnvH1D* ahist;
//     int acount = 0;

//     for (auto sample : unfitHists) {
//         std::cout << "samples in unfitHists loop: " << sample.first << std::endl;
//         acount++;
//         if (acount > 1) continue;
//         ahist = sample.second.at(0);
//         universes = ahist->GetVertErrorBandNames();
//     }

//     // make objects to contain the fit information
//     // PlotUtils::MnvH1D parameters(TString("parameters_" + aname), "fit parameters", ncat, 0.0, double(ncat));
//     // PlotUtils::MnvH2D covariance(TString("covariance_" + aname), "fit parameters", ncat, 0.0, double(ncat), ncat, 0.0, double(ncat));
//     // PlotUtils::MnvH1D fcn(TString("fcn_" + aname), "fcn", 1, 0., 1.);
//     // Change names since it doesn't really make since to do that like before -NHV
//     // PlotUtils::MnvH1D parameters(TString("h___QElike___fit_parameters___var___reconstructed"), "fit parameters", ncat, 0.0, double(ncat));
//     // PlotUtils::MnvH2D covariance(TString("h___QElike___fit_covariance___var___reconstructed"), "fit parameters", ncat, 0.0, double(ncat), ncat, 0.0, double(ncat));
//     // PlotUtils::MnvH1D fcn(TString("h___QElike___fit_fcn___var___reconstructed"), "fcn", 1, 0., 1.);

//     // add in the CV so you do a loop over universes

//     universes.push_back("CV");

//     //  now loop over all universes and fit each one
//     for (auto univ : universes) {
//         int nuniv;
//         if (univ != "CV") {
//             nuniv = ahist->GetVertErrorBand(univ)->GetNHists();
//             // fcn.AddVertErrorBandAndFillWithCV(univ, nuniv); //TODO: initialize parameters in the main script
//             // parameters.AddVertErrorBandAndFillWithCV(univ, nuniv);
//             // covariance.AddVertErrorBandAndFillWithCV(univ, nuniv);
//         } else {
//             nuniv = 1;
//         }
//         // loop over universes within a band
//         for (int iuniv = 0; iuniv < nuniv; iuniv++) {
//             std::cout << " now do the fit for " << univ << " " << iuniv << std::endl;
//             // make a local TH1F map unfitHistsCV that the fitter expects
//             std::map<const std::string, std::vector<TH1D*>> unfitHistsCV;
//             if (univ == "CV") {
//                 for (auto sample : unfitHists) {
//                     for (int i = 0; i < ncat; i++) {
//                         TString name = unfitHists.at(sample.first).at(i)->GetName() + TString("_" + univ);
//                         TH1D* hist = (TH1D*)unfitHists.at(sample.first).at(i)->Clone(name);
//                         unfitHistsCV[sample.first].push_back(hist);
//                     }
//                 }
//             } else {
//                 for (auto sample : unfitHists) {
//                     for (int i = 0; i < ncat; i++) {
//                         PlotUtils::MnvVertErrorBand* errorband = unfitHists.at(sample.first).at(i)->GetVertErrorBand(univ);
//                         if (errorband == 0) {
//                             std::cout << " no such band " << std::endl;
//                         }
//                         TString name = errorband->GetName();
//                         name += TString("_" + univ);
//                         TH1D* hist = (TH1D*)errorband->GetHist(iuniv)->Clone(name);
//                         unfitHistsCV[sample.first].push_back(hist);
//                     }
//                 }
//             }
//             std::cout << " have made the local samples for this universe" << std::endl;

//             // for (int thebin = lowBin; thebin <= hiBin; thebin++) {
//             fit::MultiScaleFactors func2(unfitHistsCV, dataHistCV, includeInFit, type, lowBin, hiBin);

//             // set parameters with lower limit of 0
//             int nextPar = 0;
//             for (unsigned int i = 0; i < func2.NDim(); ++i) {
//                 std::string name = categories[i];
//                 std::cout << " set parameter " << i << " " << name << std::endl;
//                 mini2->SetLowerLimitedVariable(i, name, 1.0, 0.1, 0.0);
//                 nextPar++;
//             }

//             if (nextPar != func2.NDim()) {
//                 std::cout << "The number of parameters was unexpected for some reason for fitHists1." << std::endl;
//                 return 6;
//             }

//             std::cout << "Have set up the parameters " << std::endl;

//             // tell it what the fit function is
//             mini2->SetFunction(func2);

//             // do the actual fit
//             bool success = true;
//             mini2->Minimize();

//             // https://root-forum.cern.ch/t/is-fit-validity-or-minimizer-status-more-important/30637
//             int status = mini2->Status();
//             std::cout << " fit status was " << status << std::endl;
//             if (status > 1) {
//                 std::cout << "Printing Results." << std::endl;
//                 mini2->PrintResults();
//                 std::cout << "FIT FAILED" << std::endl;
//                 success = false;
//                 // return 7;
//             } else {
//                 std::cout << "Printing Results." << std::endl;
//                 mini2->PrintResults();
//                 std::cout << "FIT SUCCEEDED" << std::endl;
//                 success = true;
//             }

//             // have done the fit, now rescale all histograms by the appropriate scale factors

//             const double* combScaleResults = mini2->X();
//             // make it a vector.
//             std::vector<double> ScaleResults;
//             for (int i = 0; i < func2.NDim(); i++) {
//                 ScaleResults.push_back(combScaleResults[i]);
//             }

//             if (!success) {
//                 // if it failed, just scale the components to the data with the original ratios
//                 for (auto sample : fitHists) {
//                     double tot = 0;
//                     double data = dataHist.at(sample.first)->Integral(lowBin, hiBin);
//                     for (int i = 0; i < func2.NDim(); i++) {
//                         if (univ == "CV") {
//                             tot += fitHists[sample.first][i]->Integral(lowBin, hiBin);
//                         } else {
//                             PlotUtils::MnvVertErrorBand* errorband = fitHists.at(sample.first).at(i)->GetVertErrorBand(univ);
//                             tot += errorband->GetHist(iuniv)->Integral(lowBin, hiBin);
//                         }
//                         ScaleResults[i] = data / tot;
//                     }
//                 }
//             }
//             // print out the parameters
//             std::cout << "fix <success> <status> <univ> <iuniv> <status> < <funcdim> <combScaleResults> <ScaleResults> >" << std::endl;
//             std::cout << "fix " << success << " " << status << " " << univ << " " << iuniv << " " << status;
//             for (int i = 0; i < func2.NDim(); i++) {
//                 std::cout << " " << i << " " << combScaleResults[i] << " " << ScaleResults[i];
//             }
//             std::cout << std::endl;

//             // now record the parameters and rescale the template to return as fitHists
//             if (univ == "CV") {
//                 fcn.SetBinContent(1, mini2->MinValue());
//                 for (int i = 0; i < func2.NDim(); i++) {
//                     // parameters.SetBinContent(i + 1, combScaleResults[i]);
//                     parameters[i].SetBinContent(fitbin, combScaleResults[i]);
//                     for (int j = 0; j < func2.NDim(); j++) {
//                         covariance.SetBinContent(i + 1, j + 1, mini2->CovMatrix(i, j));
//                     }
//                 }
//                 // hack the main histogram by brute force
//                 for (auto sample : fitHists) {
//                     for (int i = 0; i < func2.NDim(); i++) {
//                         int nbins = fitHists[sample.first][i]->GetNbinsX();
//                         for (int j = lowBin; j <= hiBin; j++) {
//                             fitHists[sample.first][i]->SetBinContent(j, fitHists[sample.first][i]->GetBinContent(j) * combScaleResults[i]);
//                             fitHists[sample.first][i]->SetBinError(j, fitHists[sample.first][i]->GetBinError(j) * ScaleResults[i]);
//                         }
//                     }
//                 }
//             } else {
//                 // // scale the error bands appropriately and record the changes in fcn, parameter, covariance 
//                 // TH1D *fcnhist = fcn.GetVertErrorBand(univ)->GetHist(iuniv);
//                 // fcnhist->SetBinContent(1, mini2->MinValue());
//                 // TH1D* phist = parameters.GetVertErrorBand(univ)->GetHist(iuniv);
//                 // TH2D* chist = covariance.GetVertErrorBand(univ)->GetHist(iuniv);
//                 // for (int i = 0; i < ncat; i++) {
//                 //     phist->SetBinContent(i + 1, combScaleResults[i]);
//                 //     for (int j = 0; j < ncat; j++) {
//                 //         chist->SetBinContent(i + 1, j + 1, mini2->CovMatrix(i, j));
//                 //     }
//                 // }
//                 // scale the error bands appropriately and record the changes in fcn, parameter, covariance 
//                 TH1D *fcnhist = fcn.GetVertErrorBand(univ)->GetHist(iuniv);
//                 fcnhist->SetBinContent(1, mini2->MinValue());
//                 std::vector<TH1D*> phistlist; 
//                 TH2D* chist = covariance.GetVertErrorBand(univ)->GetHist(iuniv);
//                 for (int i = 0; i < ncat; i++) {
//                     TH1D* phist = parameters.at(i)->GetVertErrorBand(univ)->GetHist(iuniv);
//                     phist->SetBinContent(fitbin, combScaleResults[i]);
//                     phistlist.push_back(phist)
//                     for (int j = 0; j < ncat; j++) {
//                         chist->SetBinContent(i + 1, j + 1, mini2->CovMatrix(i, j));
//                     }
//                 }
//                 for (auto sample : fitHists) {
//                     // need to figure out how to fill the fcn/parameter/covariance error bands.
//                     for (int i = 0; i < ncat; i++) {
//                         PlotUtils::MnvVertErrorBand* errorband = fitHists.at(sample.first).at(i)->GetVertErrorBand(univ);
//                         TH1D* hist = errorband->GetHist(iuniv);
//                         for (int j = lowBin; j <= hiBin; j++) {
//                             // HMS change to only do the bin range
//                             hist->SetBinContent(j, hist->GetBinContent(j) * combScaleResults[i]);
//                             hist->SetBinError(j, hist->GetBinError(j) * ScaleResults[i]);
//                         }
//                     }
//                     // hist->Scale(ScaleResults[i]);
//                 }
//             }
//             // }
//         }  // end of nuniv loop
//     }      // end of universes loop

//     for (auto sample : fitHists) {
//         for (int i = 0; i < ncat; i++) {
//             SyncBands(fitHists[sample.first][i]);
//         }
//     }

//     // SyncBands(&fcn);
//     // SyncBands(&parameters);
//     // SyncBands(&covariance);

//     // fcn.MnvH1DToCSV("fcn", (outputDir + "/csv/").c_str());
//     // fcn.Write();
//     // parameters.MnvH1DToCSV("parameters", (outputDir + "/csv/").c_str());
//     // covariance.MnvH2DToCSV("parameters", (outputDir + "/csv/").c_str());
//     // parameters.Write();
//     // covariance.Write();
//     // return 0;
//     SyncBands(&fcn);
//     SyncBands(&covariance);

//     for (int i = 0; i < ncat; i++) {
//         SyncBands(parameters[i]);
//     }
//     return 0;
// }
}  // namespace fit
// end namespace
