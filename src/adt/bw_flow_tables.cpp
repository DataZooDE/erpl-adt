#include <erpl_adt/adt/bw_flow_tables.hpp>

namespace erpl_adt {

namespace {
Error Todo() { return Error::NotFound("BwFlowTables", "", "not implemented", ""); }
}  // namespace

Result<BwTransformationDetail, Error> BuildBwTransformationFromTables(const BwTrfnTables&,
                                                                      const std::string&,
                                                                      const std::string&) {
    return Result<BwTransformationDetail, Error>::Err(Todo());
}

Result<BwDtpDetail, Error> BuildBwDtpFromTables(const BwDtpTables&, const std::string&,
                                                const std::string&) {
    return Result<BwDtpDetail, Error>::Err(Todo());
}

Result<BwTransformationDetail, Error> BwReadTransformationFromTables(IAdtSession&,
                                                                     const std::string&,
                                                                     const std::string&) {
    return Result<BwTransformationDetail, Error>::Err(Todo());
}

Result<BwDtpDetail, Error> BwReadDtpFromTables(IAdtSession&, const std::string&,
                                               const std::string&) {
    return Result<BwDtpDetail, Error>::Err(Todo());
}

}  // namespace erpl_adt
