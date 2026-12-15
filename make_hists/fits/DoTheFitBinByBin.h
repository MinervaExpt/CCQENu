#ifndef DOTHEFITBINBYBIN_h
#define DOTHEFITBINBYBIN_h
#include "PlotUtils/MnvH1D.h"
#include "fits/MultiScaleFactors.h"
#include <map>
#include <vector>

namespace fit{

int DoTheFitBinByBin(std::map<const std::string, std::vector< PlotUtils::MnvH1D*>> fitHists, const std::map<const std::string, std::vector< PlotUtils::MnvH1D*> > unfitHists, const std::map<const std::string, PlotUtils::MnvH1D*>  dataHist, const std::map<const std::string, bool> includeInFit, const std::vector<std::string> categories, const fit_type type = kML, const int lowBin = 1, const int hiBin = -1, const int span=1);
// int DoTheFitBinByBin(std::map<const std::string, std::vector<PlotUtils::MnvH1D*>> fitHists, const std::map<const std::string, std::vector<PlotUtils::MnvH1D*>> unfitHists, const std::map<const std::string, PlotUtils::MnvH1D*> dataHist, const std::map<const std::string, bool> includeInFit, const std::vector<std::string> categories, const std::vector<std::string> fixed_categories, const std::string outputDir, const int fitbin, const std::map<const std::string, std::vector<double>> binmap, const fit_type type = kML, const int span = 1);
};  // namespace fit
#endif
